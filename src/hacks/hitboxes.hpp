#pragma once

class GJBaseGameLayer;

namespace wb::hitboxes {
void setEnabled(bool on);
bool isEnabled();
void setFill(bool on);
void setOnDeathOnly(bool on);
void paintLayer(GJBaseGameLayer* gl);
}
