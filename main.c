#include "raylib.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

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
  Vector2 input;
  Vector2 output;
  Vector2 target;
} Sample;

typedef struct State {
  int recording;
  int currentSampleCount;
  int dataPoints;
  int logged;
  int saveToDisk;
  Vector2 initialBallInput;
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

int saveToDisk(State *state, Sample *samples) {

  if (samples == NULL || state == NULL) {
    perror("Invalid state or sample data");
    return 0;
  }

  FILE *_file = fopen("training_data.csv", "w");
  if (_file == NULL) {
    perror("Failed to open file");
    return 0;
  }

  for (int i = 0; i < state->dataPoints; i++) {
    fprintf(_file, "Sample %d, %.2f, %.2f, %.2f, %.2f, %.2f, %.2f \n", i,
            samples[i].input.x, samples[i].input.y, samples[i].output.x,
            samples[i].output.y, samples[i].target.x, samples[i].target.y);
  }

  if (fclose(_file) != 0) {
    perror("Failed to close file");
    return 0;
  }

  return 1;
}

void printSample(Sample *samples, State *state) {

  if (state->recording || state->logged) {
    return;
  }

  printf("\n --- SAMPLES --- \n");
  for (int i = 0; i < state->dataPoints; i++) {
    printf("Sample %d\n", i);
    printf("\t input : (%.2f, %.2f) \n", samples[i].input.x,
           samples[i].input.y);
    printf("\t output: (%.2f, %.2f) \n", samples[i].output.x,
           samples[i].output.y);
    printf("\t target: (%.2f, %.2f) \n", samples[i].target.x,
           samples[i].target.y);
    printf("----------------------------------\n");
  }
  state->logged = 1;

  if (state->saveToDisk) {
    int res = saveToDisk(state, samples);
    printf(res ? "Saved training sample to disk\n"
               : "Failed to write to disk\n");
  }
}

void record(Sample *samples, State *state, Ball *ball, Pad *pad) {
  /*
   * input => ball starting position (what we just recorded or hit)
   * output => pad position (where pad is currently at)
   * target => bounce off hit position (groundtruth)
   * */

  printf("Recording Sample: %d \n", state->currentSampleCount);

  int firstIndex = state->currentSampleCount == 0 ? 1 : 0;
  int hasPrev = (samples[state->currentSampleCount].input.x != 0.0f) &&
                (samples[state->currentSampleCount].input.y != 0.0f);

  // target (ground truth)
  if (firstIndex) {
    samples[state->currentSampleCount].input = state->initialBallInput;
    samples[state->currentSampleCount].target = randPos();
  } else {
    if (hasPrev) {
      samples[state->currentSampleCount - 1].target = ball->center;
    } else {
      samples[state->currentSampleCount].input = ball->center;
      samples[state->currentSampleCount].target = ball->center;
    }
  }

  // output (pad)
  samples[state->currentSampleCount].output = pad->pos;

  state->currentSampleCount++;
}

int hit(Ball *b, Pad *p) {
  if (CheckCollisionPointRec(
          b->center, (Rectangle){p->pos.x, p->pos.y, p->size.x, p->size.y})) {
    b->color = GREEN;
    return 1;
  }
  return 0;
}

void respawn(Ball *ball, Pad *pad, int respawn_ball, int respawn_pad) {
  if (ball->center.x <= screenOffset ||
      ball->center.x >= width - screenOffset ||
      ball->center.y <= screenOffset ||
      ball->center.y >= height - screenOffset) {
    ball->color = WHITE;

    if (respawn_ball) {
      ball->center = (Vector2){randPos().x, 2 * screenOffset};
    }

    if (respawn_pad) {
      pad->pos = (Vector2){randPos().x, 0.9 * height};
    }
  }
}

void run(Ball *b, Pad *p, float ft, int gravity, Sample *samples,
         State *state) {

  state->recording = state->currentSampleCount >= state->dataPoints ? 0 : 1;

  if (gravity) {
    b->center.y += b->vel.y * ft;
  }

  b->center.x += b->vel.x * ft;
  b->center.y += b->vel.y * ft;

  if (hit(b, p)) {
    b->vel.x *= -1.000005;
    b->vel.y *= -1.000005;
    b->color = WHITE;
  }

  if (b->center.x <= screenOffset || b->center.x + b->rad >= width) {
    b->vel.x *= -1.000005;
    b->color = WHITE;
    // respawn(b, p, 0, 1);
    // if (state->recording && state->currentSampleCount < state->dataPoints) {
    //   record(samples, state, b, p);
    // }
  }

  if (b->center.y <= screenOffset || b->center.y + b->rad >= height) {
    b->vel.y *= -1.000005;
    b->color = WHITE;
    respawn(b, p, 0, 1);
    if (state->recording && state->currentSampleCount < state->dataPoints) {
      record(samples, state, b, p);
    }
  }
}

void manualControl(Ball *b, float ft) {

  if (IsKeyDown(KEY_LEFT)) {
    b->center.x -= b->vel.x * ft;
  }

  if (IsKeyDown(KEY_RIGHT)) {
    b->center.x += b->vel.x * ft;
  }
}

void loadSampleFromDisk(State *state) {
  // read recorded samples from disk
  // used by model or network to train and learn
}

// introduce cost function
// configure hyperparameters
// training loops (generate weights)
// inference
// run model
// -- later (retrain and update weights)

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
  state.dataPoints = 200;
  state.logged = 0;
  state.saveToDisk = 1;
  Sample *samples = malloc(sizeof(Sample) * state.dataPoints);

  while (!WindowShouldClose()) {

    float ft = GetFrameTime();

    printSample(samples, &state);

    const char *recCount = TextFormat("Samples: %d", state.currentSampleCount);

    hit(&ball, &pad);
    run(&ball, &pad, ft, 1, samples, &state);

    BeginDrawing();
    ClearBackground(BLACK);

    drawObjects(ball, pad);

    DrawText("Recording:", 0.8 * width, 0.035 * height, 20, WHITE);
    DrawCircle(0.95 * width, 0.05 * height, 8, state.recording ? GREEN : RED);
    DrawText(recCount, 0.05 * width, 0.05 * height, 20, WHITE);

    EndDrawing();
  }

  free(samples);

  CloseWindow();

  return 0;
}
