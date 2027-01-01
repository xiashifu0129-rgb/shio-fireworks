// A night by the river. Coordinates are local to the single supplied 1664x936
// painting.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>
using namespace std;
constexpr int W = 1664, H = 936;
constexpr float T = 6.28318530718f;
struct RGB {
  unsigned char r, g, b;
};
float sat(float v) { return min(1.f, max(0.f, v)); }
float s(float x) {
  x = sat(x);
  return x * x * (3 - 2 * x);
}
float smooth(float a, float b, float u) { return s((u - a) / (b - a)); }
float sq(float x) { return x * x; }
float gauss(float x, float y) {
  float v = x * x + y * y;
  return v > 7 ? 0 : expf(-v);
}
struct C {
  float r, g, b;
  C() : r(0), g(0), b(0) {}
  C(float x, float y, float z) : r(x), g(y), b(z) {}
  C(RGB q) : r(q.r), g(q.g), b(q.b) {}
  C operator+(C t) const { return C(r + t.r, g + t.g, b + t.b); }
  C operator-(C t) const { return C(r - t.r, g - t.g, b - t.b); }
  C operator*(float t) const { return C(r * t, g * t, b * t); }
  C &operator+=(C p) {
    *this = *this + p;
    return *this;
  }
  RGB pix() const {
    return {(unsigned char)clamp(r + .5f, 0.f, 255.f),
            (unsigned char)clamp(g + .5f, 0.f, 255.f),
            (unsigned char)clamp(b + .5f, 0.f, 255.f)};
  }
};
C mix(C a, C b, float t) { return a + (b - a) * t; }
constexpr int N = W * H;
RGB src[N], eye[41][100][118], result[N];
C orig[N], img[N], bg[N], lightmap[N];
float matte[N];
mt19937 gen(471);
float rnd() { return gen() * (1.f / 4294967296.f); }
float noise() { return rnd() * 2 - 1; }
int I(int x, int y) { return y * W + x; }
template <class P> P sample(P *a, float x, float y) {
  x = clamp(x, 0.f, W - 1.001f);
  y = clamp(y, 0.f, H - 1.001f);
  int j = I(int(x), int(y));
  float f = x - int(x), g = y - int(y);
  return (a[j] * (1 - f) + a[j + 1] * f) * (1 - g) +
         (a[j + W] * (1 - f) + a[j + W + 1] * f) * g;
}
void readin(string n, void *data, size_t bytes) {
  auto file = fopen((string(getenv("TMPDIR")) + "/hana." + n).c_str(), "rb");
  if (!file || fread(data, 1, bytes, file) != bytes)
    exit(3);
  fclose(file);
}
float tower(float x, float y) {
  return gauss((x - 156) / 11, (y - 484) / 10) +
         gauss((x - 853) / 9, (y - 547) / 10);
}
// Separate the warm light from the cool sky, leave grain in the sky, not a
// cutout circle.
void prepare() {
  readin("rgb", src, sizeof(src));
  readin("eyes", eye, sizeof(eye));
  for (int i = 0; i < N; i++)
    bg[i] = orig[i] = src[i];
  static RGB neutral[630][800];
  readin("sky", neutral, sizeof(neutral));
  for (int y = 0; y < 620; y++)
    for (int x = 0; x < 780; x++) {
      int i = I(x, y);
      C a = orig[i], est = neutral[y][x];
      float dx = x - 410, dy = y - 293, r = sqrtf(sq(dx) + sq(dy));
      float amount = smooth(412, 371, r) * smooth(620, 610, y) *
                     smooth(0.024f, .001f, tower(x, y)) * smooth(783, 739, x);
      amount = max(amount, smooth(635, 596, y) * smooth(33, 7, abs(dx)) *
                               smooth(577, 596, y));
      if (y > 476)
        amount *= smooth(12, 18, abs(x - 156));
      if (amount == 0)
        continue;
      // Interpolate across bloom halo with the unaffected same-height blue sky.
      float cy = smooth(342, 139, r);
      C outer;
      float xo = sat(.5f + dx / 717);
      float a1 = dx * .124f + 6 * sinf(x * .021f + y * .012f);
      for (int j = -25; j <= 25; j += 5) {
        int v = clamp(int(y + a1 + j), 0, 625);
        C za = neutral[v][54 + j], zb = neutral[v][744 - j];
        outer += mix(za, zb, xo) * (1.f / 11);
      }
      outer = mix(outer, mix(C(neutral[y][54]), C(neutral[y][746]), xo),
                  smooth(421, 577, y));
      float haze = smooth(27, 48, est.b - est.r);
      float grain = (orig[I(x, y)].g - est.g);
      float keep = smooth(5, .5f, abs(grain)) * .77f;
      est = mix(outer, est, haze);
      est += C(1, 1, 1) * (keep * grain);
      est = mix(est, outer, cy);
      float n = noise() * 1.87f;
      est += C(n, n, n);
      bg[i] = mix(a, est, amount);
      C d = a - bg[i];
      float lum = smooth(3, 21, d.r);
      lightmap[i] = C(max(0.f, d.r), max(0.f, d.g), max(-3.f, d.b)) * lum;
    }
  // Recover the tiny exposed gaps underneath the hair. The skyline is a
  // stationary plate.
  for (int y = 506; y < 735; y++)
    for (int x = 904; x < W; x++) {
      int i = I(x, y);
      C a = orig[i];
      float m = 1;
      if (x < 1176) {
        float line = 1036 + max(0, y - 577) * .21f;
        if (y < 599 && x > line - 3)
          m = 1;
        else if (y > 597 && x >= 1160 + (y - 597) * .26)
          m = 1;
        else if (y > 638 && x < 1040)
          m = 0;
        else if (y > 657)
          m = 0;
        else if (x < 940)
          m = 0;
        else if (y >= 595 && x >= 1035 && x < 1169 && y < 605)
          m = 1;
        else
          m = max(smooth((y < 634 ? 105 : 78), y < 634 ? 56 : 52, a.b),
                  smooth(0, 17, a.r - a.g));
        if (x > 1157 && y > 599 && x >= 1160 + (y - 599) * .2)
          m = 1;
        if (y >= 604 && x > 1139 && x < 1159)
          m = 0;
        if (x < 970 && y > 627)
          m = 0;
      } else if (x > 1392 && y < 624) {
        m = smooth(111, 57, a.b);
        if (y > 606 && x > 1460)
          m *= smooth(612, 606, y);
        if (x > 1422 && x < 1482 && y > 595 && y < 622)
          m = max(m, smooth(91, 54, a.b));
      } else if (x > 1404 && y < 674 && x > 1440 + (y - 623) * .86)
        m = 0;
      if (y > 653 && x < 1178)
        m = smooth(1156 + (y - 605) * .22, 1164 + (y - 605) * .22, x);
      matte[i] = m;
      if (x < 1210 && y >= 555) {
        float u =
            x < 1048 ? 929 + abs(x - 978) * .46 : 998 - abs(x - 1115) * .53;
        C clean = sample(orig, u, y);
        if (y < 621)
          clean = sample(orig, 939 + 12 * sinf(.06f * x), y);
        bg[i] = mix(a, clean, m);
      }
      if (x > 1355 && y >= 505) {
        float u = 1548 + 60 * sinf(x * .018f);
        C clean = sample(orig, u, max(611, y));
        if (y < 611)
          clean = sample(orig, 940 + 7 * cosf(.071f * x), y);
        bg[i] = mix(a, clean, m);
      }
      if (x < 1200 && y > 539 && y < 694) {
        float dl = smooth(944, 964, x) * smooth(540, 568, y) *
                   smooth(683, 654, y) * smooth(1193, 1160, x);
        C fill = mix(sample(orig, 945 + 6 * sinf(x * .092f), y),
                     sample(orig, 1020 + 58 * sinf(.025f * x), y),
                     smooth(618, 639, y));
        // Keep a stable city line between the moving locks.
        if (y >= 614 && y < 667)
          fill =
              mix(sample(orig, 944 + 10 * sinf(x * .107f), y),
                  sample(orig, 176 + (x - 953) * .95f, y), smooth(614, 635, y));
        if (y < 637)
          fill = mix(fill, sample(orig, 755 + sin(x * .11f) * 15, y),
                     smooth(565, 620, y) * smooth(637, 620, y) * .68f);
        if (y >= 666)
          fill = sample(orig, 1111 + abs(x - 1094) * .26f, y);
        bg[i] = mix(a, fill, dl * smooth(661, 642, y));
      }
      if (x > 1356 && y > 505) {
        float nx = 930 + 10 * sinf(.042f * x);
        C clean = sample(orig, nx, y);
        clean =
            mix(clean, sample(orig, 1517 + abs(x - 1528) * .81f, max(y, 609)),
                smooth(609, 621, y));
        bg[i] = mix(a, clean,
                    smooth(1356, 1402, x) * smooth(505, 551, y) *
                        smooth(644, 617, y));
      }
    }
}
int main() {
  prepare();
  auto fp = fopen((string(getenv("TMPDIR")) + "/plate.raw").c_str(), "wb");
  auto mp = fopen((string(getenv("TMPDIR")) + "/map.raw").c_str(), "wb");
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int i = I(x, y);
      RGB plate = (x < 880 ? bg[i] : orig[i]).pix();
      fwrite(&plate, 3, 1, fp);
      // R static alpha near the hair, G/B simplified clean background/blue,
      // R/G/B neutral (sky).
      C fix = bg[i];
      RGB mask = {0, 0, 0};
      if (y >= 505 && y <= 735 && x >= 900) {
        mask.r = round(matte[i] * 255);
        mask.g = fix.g;
        mask.b = fix.b;
      }
      fwrite(&mask, 3, 1, mp);
    }
  fclose(fp);
  fclose(mp);
}
