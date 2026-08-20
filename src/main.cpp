// Spinning ASCII donut.
//
// Implements the rotation + perspective-projection + flat-shading math
// described in Andy Sloane's "Donut math" article:
// https://www.a1k0n.net/2011/07/20/donut-math.html
//
// The torus surface is swept by two angles:
//   theta - angle around the tube's circular cross-section (radius R1)
//   phi   - angle sweeping that cross-section around the donut's center (radius R2)
// The whole torus is then rotated by angle A about the x-axis and angle B
// about the z-axis, pushed out to distance K2 from the viewer, and
// projected onto the screen with perspective scale K1. Surface brightness
// comes from the dot product of the surface normal with a fixed light
// direction (pointing toward the viewer/light at -z).

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr int kScreenWidth = 80;
constexpr int kScreenHeight = 44; // taller than wide to compensate for terminal character aspect ratio
constexpr double kR1 = 1.0;       // radius of the tube
constexpr double kR2 = 2.0;       // radius of the donut (center of tube to center of torus)
constexpr double kK2 = 5.0;       // distance of the donut from the viewer
// Projection scale: chosen so the donut fills the screen nicely.
const double kK1 = kScreenWidth * kK2 * 3.0 / (8.0 * (kR1 + kR2));

constexpr double kThetaStep = 0.07; // angular resolution around the tube
constexpr double kPhiStep = 0.02;   // angular resolution around the donut

// Luminance ramp from darkest to brightest.
const std::string kLuminanceRamp = ".,-~:;=!*#$@";

// Renders one frame of the donut into `frame`, given current rotation
// angles A (about x-axis) and B (about z-axis).
void renderFrame(double A, double B, std::vector<char>& frame) {
  std::vector<double> zBuffer(kScreenWidth * kScreenHeight, 0.0);
  std::fill(frame.begin(), frame.end(), ' ');

  const double cosA = std::cos(A), sinA = std::sin(A);
  const double cosB = std::cos(B), sinB = std::sin(B);

  for (double theta = 0; theta < 2 * M_PI; theta += kThetaStep) {
    const double costheta = std::cos(theta), sintheta = std::sin(theta);

    for (double phi = 0; phi < 2 * M_PI; phi += kPhiStep) {
      const double cosphi = std::cos(phi), sinphi = std::sin(phi);

      // Point on the tube's cross-section circle, offset out to the
      // donut's center radius (this circle lives in the x-z plane before
      // being swept around by phi).
      const double circleX = kR2 + kR1 * costheta;
      const double circleY = kR1 * sintheta;

      // Sweep around the donut center by phi, then rotate the whole
      // torus by A (x-axis) and B (z-axis), and push back by K2.
      const double x = circleX * (cosB * cosphi + sinA * sinB * sinphi) -
                        circleY * cosA * sinB;
      const double y = circleX * (sinB * cosphi - sinA * cosB * sinphi) +
                        circleY * cosA * cosB;
      const double z = kK2 + cosA * circleX * sinphi + circleY * sinA;
      const double ooz = 1.0 / z; // "one over z" - used for both perspective and depth test

      const int xp = static_cast<int>(kScreenWidth / 2 + kK1 * ooz * x);
      const int yp = static_cast<int>(kScreenHeight / 2 - kK1 * ooz * y / 2.0);

      // Surface normal (before A/B rotation) is (costheta*cosphi,
      // sintheta, costheta*sinphi); L is that normal dotted with the
      // light direction (0, 1, -1)/sqrt(2), carried through the same
      // A/B rotation as the surface point above.
      const double L = cosphi * costheta * sinB - cosA * costheta * sinphi -
                        sinA * sintheta +
                        cosB * (cosA * sintheta - costheta * sinA * sinphi);

      if (L <= 0) continue; // surface faces away from the light
      if (xp < 0 || xp >= kScreenWidth || yp < 0 || yp >= kScreenHeight) continue;

      const int idx = xp + yp * kScreenWidth;
      if (ooz <= zBuffer[idx]) continue; // something closer already drawn here

      zBuffer[idx] = ooz;
      const int luminanceIndex =
          std::clamp(static_cast<int>(L * 8), 0, static_cast<int>(kLuminanceRamp.size()) - 1);
      frame[idx] = kLuminanceRamp[luminanceIndex];
    }
  }
}

void printFrame(const std::vector<char>& frame) {
  std::string out;
  out.reserve((kScreenWidth + 1) * kScreenHeight + 16);
  out += "\x1b[H"; // move cursor to top-left instead of clearing (avoids flicker)
  for (int y = 0; y < kScreenHeight; ++y) {
    out.append(frame.begin() + y * kScreenWidth, frame.begin() + (y + 1) * kScreenWidth);
    out += '\n';
  }
  std::fwrite(out.data(), 1, out.size(), stdout);
  std::fflush(stdout);
}

} // namespace

int main() {
  std::vector<char> frame(kScreenWidth * kScreenHeight, ' ');

  std::printf("\x1b[2J\x1b[?25l"); // clear screen, hide cursor

  double A = 1.0, B = 1.0;
  while (true) {
    renderFrame(A, B, frame);
    printFrame(frame);

    A += 0.04; // rotation speed about the x-axis
    B += 0.02; // rotation speed about the z-axis

    std::this_thread::sleep_for(std::chrono::milliseconds(30));
  }

  std::printf("\x1b[?25h"); // restore cursor (unreachable while the loop above runs) return 0; }
