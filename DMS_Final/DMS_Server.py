import cv2
import time
import math
import socket
import threading
import numpy as np
from ultralytics import YOLO
import mediapipe as mp
import os

# ==============================================================================
# 1. CẤU HÌNH SERVER
# ==============================================================================
HOST = '127.0.0.1'
PORT = 65432
MODEL_PATH = "DMS_Final_V3.pt" # Dùng model mới nhất của bạn

# --- CẤU HÌNH NGƯỠNG (ĐÃ TINH CHỈNH) ---
CONF_THRESHOLD = 0.5    # Tăng lên 0.5 để giảm báo ảo
EAR_THRESHOLD = 0.25
MAR_THRESHOLD = 0.40

DROP_THRESHOLD = 15
TILT_THRESHOLD = 20
TURN_RATIO_THRESHOLD = 0.45

# Timers
TIME_DISTRACT = 1.0
TIME_SLEEP = 1.2
TIME_YAWN = 1.5
TIME_DANGER = 2.0

# Landmark
LEFT_EYE = [362, 385, 387, 263, 373, 380]
RIGHT_EYE = [33, 160, 158, 133, 153, 144]
MOUTH_POINTS = [78, 81, 13, 311, 308, 402, 14, 178]

# ==============================================================================
# 2. HÀM TÍNH TOÁN (GIỮ NGUYÊN)
# ==============================================================================
def calculate_ear(eye_points, landmarks):
    P = [np.array([landmarks[idx].x, landmarks[idx].y]) for idx in eye_points]
    v = (np.linalg.norm(P[1]-P[5]) + np.linalg.norm(P[2]-P[4]))
    h = 2.0 * np.linalg.norm(P[0]-P[3])
    return v / (h + 1e-6)

def calculate_mar(mouth_points, landmarks):
    P = [np.array([landmarks[idx].x, landmarks[idx].y]) for idx in mouth_points]
    return np.linalg.norm(P[2]-P[6]) / (np.linalg.norm(P[0]-P[4]) + 1e-6)

def get_face_orientation(landmarks):
    p1 = landmarks[1]; p10 = landmarks[10]; p152 = landmarks[152]
    p33 = landmarks[33]; p263 = landmarks[263]
    pitch_val = (abs(p10.y - p1.y) / (abs(p1.y - p152.y) + 1e-6)) * 100
    mid_eye_x = (p33.x + p263.x) / 2
    face_width = abs(p263.x - p33.x)
    yaw_ratio = (p1.x - mid_eye_x) / (face_width + 1e-6)
    roll_val = math.degrees(math.atan2(p263.y - p33.y, p263.x - p33.x))
    return pitch_val, yaw_ratio, roll_val

print("Loading AI Model...")
try:
    yolo_model = YOLO(MODEL_PATH)
    face_mesh = mp.solutions.face_mesh.FaceMesh(max_num_faces=1, refine_landmarks=True)
    print("AI Ready!")
except Exception as e:
    print(f"Model Loading Error: {e}")
    exit()

# ==============================================================================
# 3. CLASS XỬ LÝ (NÂNG CẤP LOGIC)
# ==============================================================================
class DMSProcessor:
    def __init__(self, conn):
        self.conn = conn
        self.running = False
        self.mode = "IDLE"
        self.source = 0
        
        self.calibrated = False
        self.base_p = 0; self.base_y = 0; self.base_r = 0
        self.smooth_p = 0; self.smooth_y = 0; self.smooth_r = 0
        self.ALPHA = 0.7 
        
        self.t_danger = None; self.t_sleep = None    
        self.t_yawn = None; self.t_distract = None

        # [NÂNG CẤP] Buffer cho dây an toàn
        self.seatbelt_buffer = 0 
        self.SEATBELT_MAX_BUFFER = 15 # Giữ trạng thái "Có dây" trong 15 frames nếu lỡ mất dấu

    def process_frame(self, frame):
        h, w, _ = frame.shape
        rgb_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        
        status = {
            "belt_ok": False, "phone": False, "eat": False, "sunglass": False,
            "eyes_closed": False, "yawning": False, 
            "head_drop": False, "head_tilt": False, "head_turn": False
        }

        # --- A. YOLO ---
        yolo_res = yolo_model(frame, conf=CONF_THRESHOLD, verbose=False)
        
        detected_belt_this_frame = False

        for r in yolo_res:
            for box in r.boxes:
                cls_id = int(box.cls[0])
                name = yolo_model.names[cls_id]
                conf = float(box.conf[0])
                x1, y1, x2, y2 = map(int, box.xyxy[0])
                
                color = (255, 255, 255)
                name_lower = name.lower()

                # Logic nhận diện Seatbelt thông minh hơn
                if 'seat' in name_lower or 'belt' in name_lower:
                    detected_belt_this_frame = True
                    self.seatbelt_buffer = self.SEATBELT_MAX_BUFFER # Reset buffer
                    color = (0, 255, 0)
                elif 'glass' in name_lower: 
                    status["sunglass"] = True; color = (255, 0, 255)
                elif 'phone' in name_lower or 'cell' in name_lower: 
                    status["phone"] = True; color = (0, 0, 255)
                elif 'eat' in name_lower or 'drink' in name_lower: 
                    status["eat"] = True; color = (0, 165, 255)
                
                if 'hand' not in name_lower:
                    cv2.rectangle(frame, (x1, y1), (x2, y2), color, 2)
                    label = f"{name} {conf:.2f}"
                    (w_text, h_text), _ = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.5, 1)
                    cv2.rectangle(frame, (x1, y1 - 20), (x1 + w_text, y1), color, -1)
                    cv2.putText(frame, label, (x1, y1 - 5), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 0, 0), 1)

        # [LOGIC BUFFER] Nếu frame này không thấy belt, nhưng buffer vẫn còn -> Coi như vẫn có belt
        if detected_belt_this_frame:
            status["belt_ok"] = True
        else:
            if self.seatbelt_buffer > 0:
                status["belt_ok"] = True
                self.seatbelt_buffer -= 1 # Giảm dần
            else:
                status["belt_ok"] = False # Hết buffer mới báo mất dây

        # --- B. MEDIAPIPE ---
        mesh_res = face_mesh.process(rgb_frame)
        if mesh_res.multi_face_landmarks:
            for face_lms in mesh_res.multi_face_landmarks:
                lms = face_lms.landmark
                ear = (calculate_ear(LEFT_EYE, lms) + calculate_ear(RIGHT_EYE, lms)) / 2.0
                mar = calculate_mar(MOUTH_POINTS, lms)
                p_val, y_ratio, r_val = get_face_orientation(lms)
                
                self.smooth_p = (1 - self.ALPHA) * self.smooth_p + self.ALPHA * p_val
                self.smooth_y = (1 - self.ALPHA) * self.smooth_y + self.ALPHA * y_ratio
                self.smooth_r = (1 - self.ALPHA) * self.smooth_r + self.ALPHA * r_val

                if not self.calibrated:
                    self.base_p, self.base_y, self.base_r = self.smooth_p, self.smooth_y, self.smooth_r
                    self.calibrated = True
                
                diff_p = self.base_p - self.smooth_p 
                diff_y = abs(self.smooth_y - self.base_y) 
                diff_r = abs(self.smooth_r - self.base_r) 

                if mar > MAR_THRESHOLD: status["yawning"] = True
                if ear < EAR_THRESHOLD and not status["sunglass"]:
                    if not status["yawning"]: status["eyes_closed"] = True
                    else:
                        if ear < (EAR_THRESHOLD - 0.08): status["eyes_closed"] = True
                
                if diff_p > DROP_THRESHOLD: status["head_drop"] = True
                if diff_r > TILT_THRESHOLD: status["head_tilt"] = True
                if diff_y > TURN_RATIO_THRESHOLD: status["head_turn"] = True

        # --- C. ALGORITHM ---
        send_code = "SAFE"
        send_msg = "SAFE"

        # 1. DANGER
        if status["head_drop"] or status["head_tilt"]:
            if self.t_danger is None: self.t_danger = time.time()
            if (time.time() - self.t_danger) > TIME_DANGER:
                send_code = "DANGER"; send_msg = "DANGER"
        else: self.t_danger = None

        # 2. YAWN
        if send_code == "SAFE":
            if status["yawning"]:
                if self.t_yawn is None: self.t_yawn = time.time()
                if (time.time() - self.t_yawn) > TIME_YAWN:
                    send_code = "WARN_YAWN"; send_msg = "WARN_YAWN"
            else: self.t_yawn = None

        # 3. SLEEP
        if send_code == "SAFE":
            if status["eyes_closed"]:
                if self.t_sleep is None: self.t_sleep = time.time()
                if (time.time() - self.t_sleep) > TIME_SLEEP:
                    send_code = "WARN_SLEEP"; send_msg = "WARN_SLEEP"
            else: self.t_sleep = None

        # 4. DISTRACT
        if send_code == "SAFE":
            if status["phone"] or status["eat"] or status["head_turn"]:
                if self.t_distract is None: self.t_distract = time.time()
                if (time.time() - self.t_distract) > TIME_DISTRACT:
                    if status["head_turn"]: send_code = "WARN_LOOK"; send_msg = "WARN_LOOK"
                    elif status["phone"]: send_code = "WARN_PHONE"; send_msg = "WARN_PHONE"
                    elif status["eat"]: send_code = "WARN_EAT"; send_msg = "WARN_EAT"
            else: self.t_distract = None

        return send_code, send_msg, status["belt_ok"], frame

    def run_stream(self):
        cap = cv2.VideoCapture(self.source)
        while self.running and cap.isOpened():
            ret, frame = cap.read()
            if not ret: break
            code, msg, belt_ok, debug_frame = self.process_frame(frame)
            try:
                # Gửi thêm thông tin Belt: 1=OK, 0=NO
                belt_str = "1" if belt_ok else "0"
                packet = f"{code}|{msg}|{belt_str}\n"
                self.conn.sendall(packet.encode('utf-8'))
            except:
                self.running = False; break

            # GIAO DIỆN
            color_txt = (0, 255, 0)
            if code == "DANGER": color_txt = (0, 0, 255)
            elif "WARN" in code: color_txt = (0, 255, 255)
            
            # Hiển thị thêm trạng thái belt trên màn hình debug
            belt_txt = "BELT: OK" if belt_ok else "BELT: NO"
            
            cv2.rectangle(debug_frame, (0,0), (debug_frame.shape[1], 60), (0,0,0), -1)
            cv2.putText(debug_frame, f"STATUS: {msg}", (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.7, color_txt, 2)
            cv2.putText(debug_frame, belt_txt, (10, 55), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 255, 255), 1)
            
            cv2.imshow("AI VISUAL", debug_frame)
            if cv2.waitKey(1) & 0xFF == ord('q'): break
        cap.release()
        cv2.destroyAllWindows()
    
    def run_single_image(self):
        if os.path.exists(self.source):
            frame = cv2.imread(self.source)
            if frame is not None:
                code, msg, belt_ok, debug_frame = self.process_frame(frame)
                try: 
                    belt_str = "1" if belt_ok else "0"
                    self.conn.sendall(f"{code}|{msg}|{belt_str}".encode('utf-8'))
                except: pass
                cv2.imshow("AI RESULT", debug_frame)
                cv2.waitKey(3000)
                cv2.destroyWindow("AI RESULT")
        self.running = False

print(f" The server is listening at {HOST}:{PORT}...")
server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
server.bind((HOST, PORT))
server.listen()

while True:
    try:
        print("Waiting for HMI...")
        conn, addr = server.accept()
        print(f"Client connection: {addr}")
        processor = DMSProcessor(conn)
        while True:
            data = conn.recv(1024).decode('utf-8')
            if not data: break
            if "CMD:STOP" in data:
                processor.running = False; continue
            processor.running = False; time.sleep(0.5)
            parts = data.split("|"); cmd_type = parts[0]
            if cmd_type == "CMD:CAM":
                processor.mode = "CAM"; processor.source = 0; processor.running = True
                threading.Thread(target=processor.run_stream).start()
            elif cmd_type == "CMD:VID":
                processor.mode = "VID"; processor.source = parts[1]; processor.running = True
                threading.Thread(target=processor.run_stream).start()
            elif cmd_type == "CMD:IMG":
                processor.mode = "IMG"; processor.source = parts[1]; processor.running = True
                processor.run_single_image()
    except Exception as e:
        print(f"Error: {e}"); time.sleep(1)