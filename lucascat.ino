#include <ESP32Servo.h>

const int s1pin = 5;
const int s2pin = 6;

Servo servo1;
Servo servo2;

struct Move {
  float a1;
  float a2;
  float speed;  // degrees/sec
};

Move sequence[] = {
  {0,   45,  80},
  {0,  180, 200},
  {10,   90,  40},
  {0,   110,  80},
  {15,  130, 80},
  {0,   110,  80},
  {5,   90,  40},
  {0,   45,  80},
  {10,  180, 200},
  {20,   90,  40},
  {5,   110,  80},
  {9,  130, 80},
  {3,   110,  80},
  {4,   90,  40},

};
int totalMoves = sizeof(sequence) / sizeof(sequence[0]);

int           moveIndex   = 0;
bool          moving      = false;
float         startA1, startA2;
float         targetA1, targetA2;
float         currentA1  = 0;   // explicit start position
float         currentA2  = 0;
unsigned long moveStartTime = 0;
unsigned long moveDuration  = 0;

void startMove(int index) {
  if (index >= totalMoves) return;

  Move& m = sequence[index];
  startA1  = currentA1;
  startA2  = currentA2;
  targetA1 = m.a1;
  targetA2 = m.a2;

  float maxDist = max(abs(targetA1 - startA1), abs(targetA2 - startA2));
  moveDuration  = (unsigned long)((maxDist / m.speed) * 1000);
  moveStartTime = millis();
  moving        = true;
}

void update() {
  if (!moving) return;

  unsigned long elapsed = millis() - moveStartTime;

  if (elapsed >= moveDuration) {
    currentA1 = targetA1;
    currentA2 = targetA2;
    servo1.write((int)currentA1);
    servo2.write((int)currentA2);
    moving = false;
    moveIndex++;
    if (moveIndex < totalMoves) startMove(moveIndex);
    else{
      moveIndex=0;
      startMove(0);
    }
    return;
  }

  float t = (float)elapsed / (float)moveDuration;
  currentA1 = startA1 + (targetA1 - startA1) * t;
  currentA2 = startA2 + (targetA2 - startA2) * t;
  servo1.write((int)currentA1);
  servo2.write((int)currentA2);
}

void setup() {
  Serial.begin(115200);
  servo1.attach(s1pin, 1000, 2000);
  servo2.attach(s2pin, 1000, 2000);

  // Go to start position, then begin
  servo1.write((int)currentA1);
  servo2.write((int)currentA2);
  delay(500);
  startMove(0);  // <-- this was missing
}

void loop() {
  update();
}