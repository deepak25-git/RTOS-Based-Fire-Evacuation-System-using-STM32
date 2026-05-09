import serial
import pygame

# Init audio
pygame.mixer.init()
pygame.mixer.music.load("fire_alert.mp3")

ser = serial.Serial('COM7', 115200)

last_state = "SAFE"
is_playing = False

print("🎧 Audio system ready...")

while True:
    data = ser.readline().decode(errors='ignore').strip()
    print("Received:", data)

    # -------- FIRE CONDITION --------
    if "FIRE" in data:
        if not is_playing:
            print(" Starting alert...")
            pygame.mixer.music.play(-1)   # 🔁 LOOP FOREVER
            is_playing = True
            last_state = "FIRE"

    # -------- SAFE CONDITION --------
    elif "SAFE" in data:
        if is_playing:
            print(" Stopping alert...")
            pygame.mixer.music.stop()    # ⛔ STOP LOOP
            is_playing = False
            last_state = "SAFE"