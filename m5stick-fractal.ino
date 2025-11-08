#include <M5StickCPlus.h>
#include <vector>
#include <cmath>

// Fractal parameters
const int MAX_ITER = 100;
float zoom;               // Current zoom scale
float centerX;            // Center X in complex plane
float centerY;            // Center Y in complex plane

// Initial center values
const float initialCenterX = -0.5;
const float initialCenterY = 0.0;
const float initialZoom = 0.01;

// Frame parameters
int frameX, frameY;
int frameW, frameH;

// Stack for previous centers
std::vector<std::pair<float, float>> zoomStack;

// Precompute Fractal pixels to allow fast frame restoration
std::vector<uint16_t> fractalPixels;
int screenW, screenH;

// Update the enum
enum FractalType { MANDELBROT, BURNING_SHIP, JULIA, TRICORN, CELTIC, MULTIBROT };
FractalType currentFractal = MANDELBROT;

void setup() {
  M5.begin();
  M5.IMU.Init();
  M5.Lcd.setRotation(1);
  delay(1000);

  centerX = initialCenterX;
  centerY = initialCenterY;
  zoom = initialZoom;

  screenW = M5.Lcd.width();
  screenH = M5.Lcd.height();

  fractalPixels.resize(screenW * screenH, 0);

  drawFractal(); // Draw initial fractal

  // Frame = 1/4 screen area (half width & height)
  frameW = screenW / 2;
  frameH = screenH / 2;
  frameX = 0;
  frameY = (screenH - frameH) / 2;
}

void loop() {
  M5.update();

  // Move frame with accelerometer
  float accX, accY, accZ;
  M5.IMU.getAccelData(&accX, &accY, &accZ);

  int newFrameX = frameX + (int)(accY * 5);
  int newFrameY = frameY + (int)(accX * 5);

  if (newFrameX < 0) newFrameX = 0;
  if (newFrameY < 0) newFrameY = 0;
  if (newFrameX + frameW >= screenW) newFrameX = screenW - frameW - 1;
  if (newFrameY + frameH >= screenH) newFrameY = screenH - frameH - 1;

  if (newFrameX != frameX || newFrameY != frameY) {
    restoreFramePixels();
    frameX = newFrameX;
    frameY = newFrameY;
    drawFrame();
  }

  // Zoom controls
  if (M5.BtnA.wasPressed()) zoomIntoFrame();
  if (M5.BtnB.wasPressed()) zoomOutFrame();

  if (M5.Axp.GetBtnPress() == 2) {
    centerX = initialCenterX;
    centerY = initialCenterY;
    zoom = initialZoom;
    currentFractal = static_cast<FractalType>((currentFractal + 1) % 5);
    drawFractal();
  }

  delay(150);
}

void restoreFramePixels() {
  // Top & bottom edges
  for (int x = 0; x < frameW; x++) {
    M5.Lcd.drawPixel(frameX + x, frameY, fractalPixels[frameY * screenW + frameX + x]);
    M5.Lcd.drawPixel(frameX + x, frameY + frameH - 1, fractalPixels[(frameY + frameH - 1) * screenW + frameX + x]);
  }
  // Left & right edges
  for (int y = 0; y < frameH; y++) {
    M5.Lcd.drawPixel(frameX, frameY + y, fractalPixels[(frameY + y) * screenW + frameX]);
    M5.Lcd.drawPixel(frameX + frameW - 1, frameY + y, fractalPixels[(frameY + y) * screenW + frameX + frameW - 1]);
  }
}

void drawFrame() {
  M5.Lcd.drawRect(frameX, frameY, frameW, frameH, WHITE);
}

void zoomIntoFrame() {
  float left   = centerX + (frameX - screenW / 2.0) * zoom;
  float right  = centerX + ((frameX + frameW) - screenW / 2.0) * zoom;
  float top    = centerY + (frameY - screenH / 2.0) * zoom;
  float bottom = centerY + ((frameY + frameH) - screenH / 2.0) * zoom;

  zoomStack.push_back({centerX, centerY});

  centerX = (left + right) / 2.0;
  centerY = (top + bottom) / 2.0;

  zoom *= 0.5;

  drawFractal();
}

void zoomOutFrame() {
  if (!zoomStack.empty()) {
    auto last = zoomStack.back();
    zoomStack.pop_back();
    centerX = last.first;
    centerY = last.second;
  } else {
    centerX = initialCenterX;
    centerY = initialCenterY;
  }

  zoom *= 2.0;

  drawFractal();
}

void drawMandelbrot() {
  for (int py = 0; py < screenH; py++) {
    for (int px = 0; px < screenW; px++) {
      float x0 = centerX + (px - screenW / 2.0) * zoom;
      float y0 = centerY + (py - screenH / 2.0) * zoom;

      float x = 0.0, y = 0.0;
      int iter = 0;
      while (x * x + y * y <= 4.0 && iter < MAX_ITER) {
        float xtemp = x * x - y * y + x0;
        y = 2.0 * x * y + y0;
        x = xtemp;
        iter++;
      }

      uint16_t color;
      if (iter == MAX_ITER) color = TFT_BLACK;
      else {
        uint8_t c = map(iter, 0, MAX_ITER, 0, 255);
        color = M5.Lcd.color565(c, 255 - c, (c * 2) % 255);
      }

      fractalPixels[py * screenW + px] = color;
      M5.Lcd.drawPixel(px, py, color);
    }
  }
}

void drawBurningShip() {
  for (int py = 0; py < screenH; py++) {
    for (int px = 0; px < screenW; px++) {
      float x0 = centerX + (px - screenW / 2.0) * zoom;
      float y0 = centerY + (py - screenH / 2.0) * zoom;

      float x = 0.0, y = 0.0;
      int iter = 0;
      while (x * x + y * y <= 4.0 && iter < MAX_ITER) {
        float xtemp = x * x - y * y + x0;
        y = fabs(2.0 * x * y) + y0;
        x = fabs(xtemp);
        iter++;
      }

      uint16_t color;
      if (iter == MAX_ITER) {
        color = TFT_BLACK;
      } else {
        uint8_t t = map(iter, 0, MAX_ITER, 0, 255);
        uint8_t r = t;
        uint8_t g = t / 3;
        uint8_t b = t / 10;
        color = M5.Lcd.color565(r, g, b);
      }

      fractalPixels[py * screenW + px] = color;
      M5.Lcd.drawPixel(px, py, color);
    }
  }
}

void drawJulia() {
  const float juliaCX = -0.7;
  const float juliaCY = 0.27015;

  for (int py = 0; py < screenH; py++) {
    for (int px = 0; px < screenW; px++) {
      float x = centerX + (px - screenW / 2.0) * zoom;
      float y = centerY + (py - screenH / 2.0) * zoom;

      int iter = 0;
      while (x*x + y*y <= 4.0 && iter < MAX_ITER) {
        float xtemp = x*x - y*y + juliaCX;
        y = 2.0*x*y + juliaCY;
        x = xtemp;
        iter++;
      }

      uint16_t color;
      if (iter == MAX_ITER) color = TFT_BLACK;
      else {
        uint8_t c = map(iter, 0, MAX_ITER, 0, 255);
        color = M5.Lcd.color565(c, 255 - c, (c * 2) % 255);
      }

      fractalPixels[py * screenW + px] = color;
      M5.Lcd.drawPixel(px, py, color);
    }
  }
}

void drawTricorn() {
  for (int py = 0; py < screenH; py++) {
    for (int px = 0; px < screenW; px++) {
      float x0 = centerX + (px - screenW / 2.0) * zoom;
      float y0 = centerY + (py - screenH / 2.0) * zoom;

      float x = 0.0, y = 0.0;
      int iter = 0;
      while (x*x + y*y <= 4.0 && iter < MAX_ITER) {
        float xtemp = x*x - y*y + x0;
        y = -2.0*x*y + y0; // conjugate for Tricorn
        x = xtemp;
        iter++;
      }

      uint16_t color = (iter == MAX_ITER) ? TFT_BLACK :
                       M5.Lcd.color565(map(iter, 0, MAX_ITER, 0, 255), 255 - map(iter, 0, MAX_ITER, 0, 255), (map(iter, 0, MAX_ITER, 0, 255) * 2) % 255);
      fractalPixels[py * screenW + px] = color;
      M5.Lcd.drawPixel(px, py, color);
    }
  }
}

void drawCelticMandelbrot() {
  for (int py = 0; py < screenH; py++) {
    for (int px = 0; px < screenW; px++) {
      float x0 = centerX + (px - screenW / 2.0) * zoom;
      float y0 = centerY + (py - screenH / 2.0) * zoom;

      float x = 0.0, y = 0.0;
      int iter = 0;
      while (x*x + y*y <= 4.0 && iter < MAX_ITER) {
        float xtemp = fabs(x*x - y*y) + x0;
        y = 2.0*x*y + y0;
        x = xtemp;
        iter++;
      }

      uint16_t color = (iter == MAX_ITER) ? TFT_BLACK :
                       M5.Lcd.color565(map(iter, 0, MAX_ITER, 0, 255), 255 - map(iter, 0, MAX_ITER, 0, 255), (map(iter, 0, MAX_ITER, 0, 255) * 2) % 255);
      fractalPixels[py * screenW + px] = color;
      M5.Lcd.drawPixel(px, py, color);
    }
  }
}

void drawMultibrot() {
  const int power = 3; // cubic Multibrot
  for (int py = 0; py < screenH; py++) {
    for (int px = 0; px < screenW; px++) {
      float x0 = centerX + (px - screenW / 2.0) * zoom;
      float y0 = centerY + (py - screenH / 2.0) * zoom;

      float x = 0.0, y = 0.0;
      int iter = 0;
      while (x*x + y*y <= 4.0 && iter < MAX_ITER) {
        float r = sqrt(x*x + y*y);
        float theta = atan2(y, x);
        float xtemp = pow(r, power) * cos(power * theta) + x0;
        y = pow(r, power) * sin(power * theta) + y0;
        x = xtemp;
        iter++;
      }

      uint16_t color = (iter == MAX_ITER) ? TFT_BLACK :
                       M5.Lcd.color565(map(iter, 0, MAX_ITER, 0, 255), 255 - map(iter, 0, MAX_ITER, 0, 255), (map(iter, 0, MAX_ITER, 0, 255) * 2) % 255);
      fractalPixels[py * screenW + px] = color;
      M5.Lcd.drawPixel(px, py, color);
    }
  }
}

void drawFractal() {
  M5.Lcd.fillScreen(BLACK);
  switch(currentFractal) {
    case MANDELBROT: drawMandelbrot(); break;
    case BURNING_SHIP: drawBurningShip(); break;
    case JULIA: drawJulia(); break;
    case TRICORN: drawTricorn(); break;
    case CELTIC: drawCelticMandelbrot(); break;
    case MULTIBROT: drawMultibrot(); break;
  }
}
