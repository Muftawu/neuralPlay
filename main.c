#include "raylib.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/*
 * New game plan: Using neural networks to figure out how to avoid losing a
 * customzied game of pong. Goal: AI learns to use a single paddle to prevent
 * the ball from hitting the window edges.
 * */

#define FPS 60
#define BALL_RAD 15
#define PAD_HEIGHT 20
#define PAD_WIDTH 100

int width = 800;
int height = 800;
int screenOffset = 20;

typedef struct Ball {
  Vector2 center;
  int rad;
  Vector2 vel;
  Color color;
} Ball;

typedef struct Pad {
  Vector2 pos;
  Vector2 size;
  Color color;
} Pad;

typedef struct Sample {
  Vector2 source;
  Vector2 target;
} Sample;

typedef struct State {
  int recording;
  int currentSampleCount;
  int dataPoints;
  int logged;
} State;

float randFloat() { return (double)rand() / RAND_MAX; }

Vector2 randPos() {
  return (Vector2){(int)(randFloat() * 0.8 * width),
                   (int)(randFloat() * 0.8 * height)};
}

void drawObjects(Ball b, Pad p) {
  DrawCircleV(b.center, b.rad, b.color);
  DrawRectangleV(p.pos, p.size, p.color);
}

void printSample(Sample *samples, State *state) {

  if (state->recording || state->logged) {
    return;
  }

  printf("=== SAMPLES ===\n");
  for (int i = 0; i < state->dataPoints; i++) {
    printf("Sample %d: [%d, %d] -> [%d, %d]\n", i, samples[i].source.x,
           samples[i].source.y, samples[i].target.x, samples[i].target.y);
  }
  state->logged = 1;
}

void record(Sample *samples, State *state, Ball *ball, Pad *pad) {

  if (state->currentSampleCount >= state->dataPoints) {
    return;
  }

  // printf("current sample count: %d \n", state->currentSampleCount);
  Vector2 src = (Vector2){ball->center.x, ball->center.y};
  Vector2 trg = (Vector2){pad->pos.x, pad->pos.y};
  // printf("source: %f, %f \n", src.x, src.y);
  // printf("target: %f, %f \n", trg.x, trg.y);

  // printf("len: samples: %d \n", sizeof(samples));
  // printf("len: samples/samples[0]: %d \n", sizeof(samples) /
  // sizeof(samples[0]));

  // samples[state->currentSampleCount].source = src;
  // samples[state->currentSampleCount].source = ball->center;

  // samples[state->currentSampleCount].target = (Vector2)pad->pos;
  // samples[state->currentSampleCount].target = pad->pos;

  // samples[state->currentSampleCount].source = (Vector2){ball->center.x,
  // ball->center.x}; samples[state->currentSampleCount].target =
  // (Vector2){pad->pos.x, pad->pos.y};
}

int hit(Ball *b, Pad *p) {
  if (CheckCollisionPointRec(
          b->center, (Rectangle){p->pos.x, p->pos.y, p->size.x, p->size.y})) {
    printf("[HIT]\n");
    b->color = GREEN;
    return 1;
  }
  return 0;
}

void increaseCount(State *state) {
  if (state->currentSampleCount >= state->dataPoints) {
    state->recording = 0;
    return;
  }

  state->currentSampleCount++;
}

void run(Ball *b, Pad *p, float ft, int gravity, Sample *samples,
         State *state) {

  if (gravity) {
    b->center.y += b->vel.y * ft;
  }

  b->center.x += b->vel.x * ft;
  b->center.y += b->vel.y * ft;

  if (b->center.x <= screenOffset || b->center.x + b->rad >= width) {
    b->vel.x *= -1.000005;
    b->color = WHITE;
    if (state->recording) {
      record(samples, state, b, p);
      increaseCount(state);
    }
  }

  if (b->center.y <= screenOffset || b->center.y + b->rad >= height) {
    b->vel.y *= -1.000005;
    b->color = WHITE;
    if (state->recording && state->currentSampleCount <= state->dataPoints) {
      record(samples, state, b, p);
      increaseCount(state);
    }
  }
}

void respawn(Ball *ball, Pad *pad) {
  if (ball->center.x <= screenOffset ||
      ball->center.x >= width - screenOffset ||
      ball->center.y <= screenOffset ||
      ball->center.y >= height - screenOffset) {
    printf("BALL OUT OF BOUNDS\n");
    ball->color = WHITE;
    ball->center = (Vector2){randPos().x, 2 * screenOffset};
    pad->pos = (Vector2){randPos().x, 0.9 * height};
  }
}

void manualControl(Ball *b, Pad *p, float ft, int gravity) {

  if (IsKeyDown(KEY_LEFT)) {
    b->center.x -= b->vel.x * ft;
  }

  if (IsKeyDown(KEY_RIGHT)) {
    b->center.x += b->vel.x * ft;
  }
}

int main(void) {

  srand(time(0));

  InitWindow(width, height, "Neural Play");
  SetTargetFPS(FPS);

  Ball ball;
  ball.center = (Vector2){randPos().x, 2 * screenOffset};
  ball.rad = BALL_RAD;
  ball.vel = (Vector2){500, 500};
  ball.color = WHITE;

  Pad pad;
  pad.pos = (Vector2){randPos().x, 0.9 * height};
  pad.color = BROWN;
  pad.size = (Vector2){PAD_WIDTH, PAD_HEIGHT};

  State state;
  state.recording = 1;
  state.currentSampleCount = 0;
  state.dataPoints = 5;

  Sample *samples = malloc(sizeof(Sample) * state.dataPoints);

  printf("len: sizeof(samples): %d \n", sizeof(samples));
  printf("len: sizeof(samples)/sizeof(samples[0]): %d \n",
         sizeof(samples) / sizeof(samples[0]));

  while (!WindowShouldClose()) {

    float ft = GetFrameTime();

    printSample(samples, &state);

    const char *recState =
        TextFormat("Recording: %s", state.recording ? "ON" : "OFF");
    const char *recCount = TextFormat("Samples: %d", state.currentSampleCount);

    hit(&ball, &pad);
    run(&ball, &pad, ft, 1, &samples, &state);

    BeginDrawing();
    ClearBackground(BLACK);

    drawObjects(ball, pad);

    DrawText(recState, 0.05 * width, 0.1 * height, 20, WHITE);
    DrawText(recCount, 0.05 * width, 0.05 * height, 20, WHITE);

    EndDrawing();
  }

  free(samples);

  CloseWindow();
}
