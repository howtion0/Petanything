#pragma once
#include "atri_runtime.h"
#include <cstdint>

// A single render task owns all model objects and resource swaps.
// HTTP only writes inactive slots and submits a request to that task.
namespace pet {
bool Initialize();
bool Render(uint16_t* full_frame, const AtriInput* input, bool dialogue, float mouth);
// Nonblocking button request. False means not ready or another operation active.
bool RequestNextModel();
// Render task only; optional static notification for a completed local switch.
const char* ProcessUpdates();
void Shutdown();
void StartHttpServer();
void SeedBackupWifi();
// Single board-input task feeds real accelerometer data in screen axes, in g.
// This is separate from AtriImuState: SC7A20H has no gyroscope.
void SetAcceleration(float screen_x_g, float screen_y_g, float z_g, bool valid);
unsigned FrameIntervalMs();
}
