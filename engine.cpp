// 汐夜 / light score — a freestanding CPU renderer for WebAssembly. One
// texture, one pose field.
using U = unsigned char;
#define EXPORT extern "C" __attribute__((visibility("default")))
extern "C" float sinf(float), cosf(float), expf(float);
constexpr float T = 6.28318530718f;
constexpr int W = 1664, H = 936;
float lo(float x, float y) { return x < y ? x : y; }
float hi(float x, float y) { return x > y ? x : y; }
float sat(float a) { return lo(1, hi(a, 0)); }
float sq(float v) { return v * v; }
float S(float a, float b, float v) {
  v = sat((v - a) / (b - a));
  return v * v * (3 - 2 * v);
}
float pulse(float t, float a, float b, float c, float d) {
  return S(a, b, t) * S(d, c, t);
}
float gauss(float x, float y) {
  float q = x * x + y * y;
  return q > 6 ? 0 : expf(-q);
}
struct Pixel {
  U r, g, b, a;
};
U byte(float x) { return (U)lo(255, hi(0, x + .5f)); }
struct C {
  float r, g, b;
  C operator*(float a) const { return {r * a, g * a, b * a}; }
  C operator+(C a) const { return {r + a.r, g + a.g, b + a.b}; }
  void operator+=(C a) {
    r += a.r;
    g += a.g;
    b += a.b;
  }
  Pixel color() const { return {byte(r), byte(g), byte(b), 255}; }
};
constexpr C white{1, 1, 1};
C color(Pixel a) { return {(float)a.r, (float)a.g, (float)a.b}; }
C mix(C a, C b, float k) { return a * (1 - k) + b * k; }
Pixel plate[W * H], mapTex[W * H], lids[826 * 300], words[480 * 120],
    pixels[W * H];
EXPORT Pixel *tex(int which) {
  return which == 0 ? plate : which == 1 ? mapTex : which == 2 ? lids : words;
}
struct V {
  float x, y;
  V operator+(V b) const { return {x + b.x, y + b.y}; }
  V operator*(float f) const { return {x * f, y * f}; }
};
unsigned seed = 16;
float rnd() {
  seed ^= seed << 13;
  seed ^= seed >> 17;
  seed ^= seed << 5;
  return (float)seed * (1.f / 4294967296.f);
}
float rn() { return 2 * rnd() - 1; }
V dots[1650];
int nDots = 0;
float letters = 4;
EXPORT int lettering(int n) {
  nDots = 0;
  letters = n;
  seed = 503;
  // Reservoir sampling keeps strokes balanced even for dense glyphs.
  int seen = 0;
  for (int y = 1; y < 119; y += 2)
    for (int x = 0; x < 120 * n; x += 2) {
      if (words[y * 480 + x].r < 80)
        continue;
      int i = seen < 1650 ? seen : int(rnd() * (seen + 1));
      seen++;
      if (i < 1650) {
        dots[i] = {x - 60.f * n + rn() * .8f, y - 60.f + rn() * .8f};
        if (nDots < 1650)
          nDots++;
      }
    }
  return nDots;
}
int w, h;
float scale, inv, clockT;
struct Cue {
  float x, y, age, size;
  int type, filter, id;
};
Cue events[34];
int count;
constexpr C palette[] = {{1, .585, .18}, {1, .22, .41}, {.18, .65, 1},
                         {.28, 1, .69},  {.64, .32, 1}, {1, .86, .64}};
C tint;
float power, high, nudge, blink, wind, nod, breathe, lean, watch, lift, lightX;
int x0, y0;
float key;
EXPORT void start(int width, float t) {
  w = width;
  h = width * 9 / 16;
  scale = w / 1664.f;
  inv = 1664.f / w;
  clockT = t;
  count = 0;
}
EXPORT void add(float x, float y, float age, float size, int type, int filter,
                int id) {
  if (count >= 34 || age < -1.2f || age > 4.3f)
    return;
  events[count++] = {x, y, age, size, type, filter, id};
}
void direct(float windKnob, float gain, float angle, float blinkCue,
            float windCue, float nodCue) {
  float k = clockT * T / 12;
  float sum = 0, sx = 0, sy = 0, reaction = 0, follow = 0, horiz = 0, vert = 0;
  C c = {0, 0, 0};
  for (int i = 0; i < count; i++) {
    Cue &e = events[i];
    float a = e.age;
    float flash = pulse(a, -.04f, .095f, .22f, 2.78f) *
                  (.8f + .74f * gauss((a - .126f) * 7, 0));
    if (e.type == 3)
      flash += .46f * pulse(a, .1f, .72f, 1.91f, 3.1f);
    float f = e.size * (flash + .069f * pulse(a, -.89f, -.28f, .02f, .23f)) *
              (.7f + .00053f * e.x);
    c += palette[e.filter] * f;
    sx += f * e.x;
    sy += f * e.y;
    sum += f;
    float b = pulse(a, -.89f, -.02f, .63f, 2.5f);
    follow += b;
    horiz += e.x * b;
    vert += (e.y + 319 * S(.05, -.94, a)) * b;
    reaction += pulse(a, -.46f, .26f, .72f, 2.8f) * (381 - e.y) * .00445f;
  }
  tint = sum > .001f ? c * (1 / sum) : palette[0];
  power = lo(1.85f, sum) * gain;
  high = (sum > .001f ? (326 - sy / sum) / 277 : 0);
  lightX = sum > .001f ? sx / sum / 920.f : .5f;
  lift = follow > .001f ? ((vert / follow - 311) * .030f) * lo(follow, 1) : 0;
  watch = follow > .001f ? ((horiz / follow - 350) * .006f) * lo(follow, 1) : 0;
  blink = sat(blinkCue);
  wind = lo(1.37f, windKnob * (.41f + .24f * sinf(3 * k - 1.23f) +
                               .18f * sinf(5 * k + .1f)) +
                       .85f * windCue);
  nod = .006f * sinf(k * 2) - .036f * lo(1.12f, reaction) + angle * .094f +
        nodCue * .10f;

  breathe = sinf(k * 3 - .28f);
  key = power * .52f;
  nudge = sinf(k * 2) * .35f;
  lean = -nod * 76 + 3 * sinf(k - .51f);
}
C bilinear(Pixel *buf, float u, float v) {
  u = lo(W - 1.01f, hi(0, u));
  v = lo(H - 1.01f, hi(0, v));
  int j = int(v) * W + int(u);
  u -= int(u);
  v -= int(v);
  return mix(mix(color(buf[j]), color(buf[j + 1]), u),
             mix(color(buf[j + W]), color(buf[j + W + 1]), u), v);
}
struct Grid {
  float u, v, mask, gl, soft;
  Grid operator+(Grid b) const {
    return {u + b.u, v + b.v, mask + b.mask, gl + b.gl, soft + b.soft};
  }
  Grid operator*(float a) const {
    return {u * a, v * a, mask * a, gl * a, soft * a};
  }
};
Grid warp(float x, float y) {
  float k = clockT * T / 12, cap = S(728, 585, y) * S(888, 978, x),
        body = S(950, 744, y);
  float a = nod * cap, cs = cosf(a), sn = sinf(a);
  float X = x - 1280 - lean * cap - breathe * 2.2f * body,
        Y = y - 408 - (nod * 60 * cap - breathe * 4 * body);
  float u = X * cs - Y * sn + 1280, v = Y * cs + X * sn + 408;
  // Keep the rigid eye, nose and lacquered hairpins out of the flexible field.
  float stiff = S(1210, 1150, u) * pulse(v, 269, 317, 524, 564) +
                pulse(u, 1217, 1263, 1352, 1410) * pulse(v, 131, 186, 271, 312);
  float wave = sinf(5 * k - .019f * u + .016f * v) +
               .6f * sinf(11 * k + .028f * u + .011f * v);
  float flex = 1 - sat(stiff),
        tail = flex * S(1351, 1620, u) * S(185, 520, v) * S(655, 579, v);
  v += tail * (wind * (39 + 10 * wave) + 6 * wave + 2 * sinf(2 * k));
  u -= tail * (wind * 8 + 4 * sinf(k * 7 + v * .021f)) * S(1664, 1595, x);
  float w1 = flex * gauss((u - 1303) / 77, (v - 556) / 73),
        w2 = flex * gauss((u - 1182) / 42, (v - 426) / 67),
        w3 = gauss((u - 1000) / 85, (v - 604) / 46);
  u -= w1 * (wind * 15 + 3 * sinf(5 * k)) + w2 * (wind * 12 + 2 * sinf(7 * k)) +
       w3 * (6 * wind + 3 * sinf(6 * k));
  v += w1 * (wind * 9 + 2 * sinf(k * 6 - .2f)) +
       w2 * (wind * 5 + 1.8f * sinf(6 * k)) +
       w3 * (14 * wind + 5 * sinf(k * 4 + 1.7f));
  u -= gauss((u - 1008) / 65, (v - 247) / 122) *
       (9 * wind + 3 * sinf(6 * k - .023f * v));
  v += gauss((u - 1046) / 14, (v - 500) / 10) * (1.9f * key + 2 * nudge);
  v += gauss((u - 1108) / 52, (v - 278) / 18) * (key * 3.2f - 3.4f * blink);
  if (y < 154)
    v = y + (v - y) * S(0, 154, y);
  if (x > 1550)
    u = x + (u - x) * S(1664, 1550, x);
  if (y > 588) {
    float z = S(1404, 1520, x) * S(580, 634, y) * S(758, 681, y);
    u += (x - u) * z;
    v += (y - v) * z;
  }
  if (y > 683 && x < 1122)
    u = x + (u - x) * S(986, 1122, x);
  float ma = pulse(y, 537, 603, 667, 719) * S(510, 563, v) *
             (S(1191, 1160, x) + S(1372, 1392, x) * S(669, 621, y));
  float gl = (gauss((u - 1086) / 8, (v - 339) / 10) +
              .5f * gauss((u - 1086) / 8, (v - 366) / 13)) *
                 (1 - blink) +
             gauss((u - 1293) / 10, (v - 462) / 10) * .75f;
  float soft = .6f * gauss((u - 1053) / 109, (v - 388 + high * 68) / 154) +
               .33f * gauss((u - 1025) / 183, (v - 138 + high * 37) / 126) +
               .25f * gauss((u - 1155) / 210, (v - 831 + high * 62) / 156);
  return {u, v, ma, gl, soft};
}
Grid grid[123][103];
void face() {
  for (int j = 0; j <= 117; j++)
    for (int i = 0; i <= 98; i++)
      grid[j][i] = warp(i * 8 + 880, j * 8);
  // Fresh eyelids from the texture atlas, no frame-to-frame feedback.
  int e = int(blink * 20 + .5f);
  for (int y = 0; y < 100; y++)
    for (int x = 0; x < 118; x++)
      plate[(298 + y) * W + x + 1050] =
          lids[(e / 7 * 100 + y) * 826 + e % 7 * 118 + x];
  float cx = watch * (1 - blink), cy = lift * (1 - blink);
  for (int row = 0; row < h; row++) {
    float y = row * inv, q = y * .125f;
    int j = int(q);
    float fy = q - j;
    int xx = int(880 * scale);
    for (int i = 0; i < 98; i++) {
      Grid a = grid[j][i] * (1 - fy) + grid[j + 1][i] * fy,
           b = grid[j][i + 1] * (1 - fy) + grid[j + 1][i + 1] * fy;
      int end = i == 97 ? w : int((888 + i * 8) * scale);
      for (; xx < end; xx++) {
        float x = xx * inv, f = (x - 880) * .125f - i;
        Grid p = a * (1 - f) + b * f;
        float u = p.u, v = p.v;
        if (u > 1074 && u < 1108 && v > 324 && v < 386) {
          float z =
              pulse(u, 1074, 1083, 1095, 1108) * pulse(v, 324, 336, 371, 386);
          u -= z * cx;
          v -= z * cy;
        }
        C c = bilinear(plate, u, v);
        if (p.mask > .001f && v > 506 && v < 733 && x > 904) {
          float m = bilinear(mapTex, u, v).r;
          Pixel bg = mapTex[int(y) * W + int(x)];
          c = mix(
              c,
              {bg.g * (bg.g > bg.b ? 1.34f : .715f), (float)bg.g, (float)bg.b},
              p.mask * (1 - m / 255));
        }
        float warm = S(53, 151, c.r), rim = S(4, 54, c.r - c.b),
              silk = S(76, 168, c.r) * S(581, 795, v);
        // Approximate the moving terminator across the cheek. Skin, fabric and
        // specular highlights are separate.
        float lit = power * (.25f + warm * .75f);
        float plane =
            S(51, -4, u - 1064 + high * (v - 397) * .19f - lightX * 26) *
            pulse(v, 230, 310, 548, 595);
        c += C{-31, -19, -8} * (warm * .94f + rim * .24f);
        c += tint *
             (lit * (56 * p.soft + rim * 25 + 27 * warm * plane + 12 * silk));
        c += mix(tint, white, .34f) * (p.gl * power * 98);
        if (u > 1078 && u < 1097 && v > 332 && v < 355) {
          float g = sq((u - 1086 - lightX * 7) / 2.45f) +
                    sq((v - 343 + high * 5) / 3.3f);
          c += mix(tint, white, .6f) * (185 * power * sat(1 - g) * (1 - blink));
        }
        pixels[row * w + xx] = c.color();
      }
    }
  }
}
void landscape() {
  float k = clockT * T / 12;
  int end = int(880 * scale);
  for (int row = 0; row < h; row++) {
    float y = row * inv, d = S(721, 747, y) * S(832, 763, y);
    float shift = 3 * sinf(.414f * y - 6 * k) + 1.9f * sinf(.91f * y + 8 * k),
          bob = 1.4f * sinf(y * .427f + 4 * k);
    for (int x = 0; x < end; x++) {
      float u = x * inv;
      C c;
      if (d > .01f) {
        float wave = d * S(6, 24, __builtin_fabsf(y - 859 + .0355f * u));
        float v = y + wave * bob;
        c = bilinear(plate, u + shift * wave, v);
      } else
        c = bilinear(plate, u, y);
      pixels[row * w + x] = c.color();
    }
  }
}
void plus(int x, int y, C c) {
  if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h)
    return;
  Pixel &p = pixels[y * w + x];
  p = (color(p) + c).color();
}
void dot(float x, float y, C c) {
  int u = int(x), v = int(y);
  float a = x - u, b = y - v;
  plus(u, v, c * ((1 - a) * (1 - b)));
  plus(u + 1, v, c * (a * (1 - b)));
  plus(u, v + 1, c * ((1 - a) * b));
  plus(u + 1, v + 1, c * (a * b));
}
void streak(V a, V b, C c) {
  float dx = b.x - a.x, dy = b.y - a.y;
  int n = 1 + int(hi(__builtin_fabsf(dx), __builtin_fabsf(dy)));
  n = n > 100 ? 100 : n;
  for (int i = 0; i < n; i++) {
    float f = float(i) / n;
    dot(a.x + dx * f, a.y + dy * f, c * (.68f + f * .38f));
  }
}
void halo(float x, float y, float rw, float rh, C c) {
  int x0 = hi(0, x - rw), x1 = lo(w, x + rw + 1), y0 = hi(0, y - rh),
      y1 = lo(h, y + rh + 1);
  float iw = 1 / rw, ih = 1 / rh;
  for (int v = y0; v < y1; v++) {
    float q = 1 - sq((v - y) * ih);
    for (int u = x0; u < x1; u++) {
      float d = q - sq((u - x) * iw);
      if (d <= 0)
        continue;
      Pixel &p = pixels[v * w + u];
      p = (color(p) + c * (d * d * d)).color();
    }
  }
}
void pin(float x, float y, C c, float s) {
  dot(x, y, c * 1.3f);
  halo(x, y, 2.3f * s, 2.3f * s, c * .47f);
  halo(x, y, 7 * s, 7 * s, c * .116f);
}
void wake(float x, float t, float r, C c) {
  float k = clockT * T / 12;
  seed = 9751;
  for (int j = 0; j < 196; j++) {
    float d = rnd(), u = x + rn() * (38 + 111 * d) * r, y = 731 + d * 91;
    float flick = sq(.55f + .45f * sinf((4 + j % 5) * k + rn() * T));
    halo((u + 7 * sinf(y * .67f + 6 * k)) * scale, y * scale,
         (5 + 26 * rnd()) * scale, hi(1.4f, 2.8f * scale),
         c * (105 * flick * (1 - d) * r));
  }
}
void burst(Cue e) {
  float a = e.age, R = e.size, s = scale, sz = lo(1.2f, .44f + scale * .76f);
  float qx = e.x * scale, qy = e.y * scale;
  C col = palette[e.filter], tip = mix(col, white, .47f);
  seed = 7 + e.id * 4871;
  if (a < .27f) {
    for (int n = 0; n < 152; n++) {
      float d = rnd() * .43f, u = a - d, p = 1 + u / .89f, off = rn();
      if (u > 0 || p < 0)
        continue;
      float x = qx + (21 * (1 - p) + off * (1 + 8 * d) + 3 * sinf(p * 9)) * s,
            y = qy + (618 - e.y) * s * (1 - p) * (1 - .5f * p) + sq(d) * 74 * s;
      float b = S(.025f, .19f, p) * sq(1 - d / .43f);
      dot(x, y, tip * (b * 158));
      if (n % 6 == 0)
        halo(x, y, 6 * s, 10 * s, col * (b * 15));
    }
  }
  if (a < 0 || a > 3.67f)
    return;
  seed = 8671 + e.id * 3741;
  float core =
      (.97f * sq(S(.4f, 0, a)) + .17f * S(2.75f, 0, a)) * S(-.019f, .071f, a);
  float fall = pulse(a, 0, .08f, .16f, 3.45f);
  float bloom = R * s * (118 + 196 * S(0, .9f, a));
  halo(qx, qy, bloom * 1.55f, bloom * 1.35f, col * (29 * fall + 39 * core));
  halo(qx, qy, bloom * .7f, bloom * .7f, col * (130 * core));
  halo(qx, qy, 47 * s, 47 * s, tip * (286 * core));
  if (e.type == 0 && a < 2.35f) {
    float r = R * s * (47 + 31 * a);
    halo(qx + 11 * a * wind * s, qy + 26 * a * a * s, r, r, col * (47 * fall));
  }

  if (core > .26f) {
    float g = core * 108 * s;
    halo(qx, qy, g * 2, 5 * s, tip * (87 * core));
    halo(qx, qy, 5 * s, g, tip * (61 * core));
  }
  int type = e.type;
  int rays = type == 0 ? 113 : type == 1 ? 171 : type == 2 ? 134 : 66;
  float drag = 1.76f, stretch = 1 - expf(-a * drag), age2 = a * a;
  float low = type == 0 ? 25 : 22;
  float drift = 17 * wind * a;
  for (int i = 0; i < rays; i++) {
    float phi = T * (i + .44f * rn()) / rays, speed = rnd(), tw = rnd(),
          swing = rn(), hue = rnd(), jitter = rnd();
    float radius = (type == 0   ? 365
                    : type == 1 ? 272
                    : type == 2 ? 244
                                : 293) *
                   s * R;
    float length = type == 2 ? (i % 2 ? .98f : .574f) + .035f * swing
                             : .32f + .68f * speed;
    float vx = radius * length * cosf(phi),
          vy = radius * length * sinf(phi) * (type == 0 ? .89f : 1.f);
    float end = (type == 0   ? 2.05f
                 : type == 1 ? 1.47f
                 : type == 2 ? 1.31f
                             : 1.27f) +
                tw * (type == 0 ? 1.51f : 1.13f);
    if (a >= end)
      continue;
    float br = pulse(a, 0, .062f, end * .53f, end) *
               (.76f + .24f * sinf(14 * a + 21 * tw));
    C shade =
        type == 2 && i % 2 ? mix(white, col, .47f) : mix(col, tip, hue * .62f);
    V pos = {qx + vx * stretch + drift * s,
             qy + vy * stretch + s * (low + jitter * 13) * age2};
    if (pos.y < 615 * s && pos.x < 922 * s) {
      pin(pos.x, pos.y, tip * (199 * br * S(922 * s, 833 * s, pos.x)), sz);
    }
    int steps = type == 0 ? 18 : type == 1 ? 10 : 7;
    float tail = (type == 0 ? 1.08f : type == 1 ? .41f : .23f) + jitter * .23f;
    V prev = pos;
    unsigned keep = seed;
    for (int j = 1; j <= steps; j++) {
      float f = float(j) / steps, b = a - f * tail;
      if (b < 0)
        break;
      float d = 1 - expf(-b * drag);
      V pt = {qx + vx * d +
                  s * (drift * (1 - f * .5f) +
                       swing * f * 8 * sinf(3 * b + 4 * tw)),
              qy + vy * d + s * (low + jitter * 13) * (b * b + f * f * .38f)};
      float glow =
          S(922 * s, 833 * s, pt.x) * br * (1 - f * .84f) *
          (.48f + .52f * sq(sinf(tw * 31 + b * 6 + jitter * 4 + j * 3.9f))) *
          S(609 * s, 561 * s, pt.y);
      if (pt.y < 617 * s && (a < .77f || rnd() > .17f))
        streak(pt, prev, shade * (glow * (type == 0 ? 335 : 227)));
      if (tw > .16f && j % 2 == 0 && pt.y < 612 * s) {
        dot(pt.x + rn() * 1.35f, pt.y + 2 * rn(), tip * (glow * 257));
        if (type == 0)
          halo(pt.x, pt.y, 5.2f * sz, 5.2f * sz, col * (glow * 27));
      }
      prev = pt;
    }
    seed = keep;
  }
  if (type == 3) {
    float k = S(0, .88f, a), z = S(1.84f, 3.21f, a),
          fontScale = lo(1.5f, 568.f / (letters * 120)) * s * lo(1.2f, R);
    seed = 81 + e.id * 39;
    for (int i = 0; i < nDots; i++) {
      float spin = rnd() * T, xx = rn() * 130, yy = rn() * 129, off = rnd();
      float arrive = S(.075f, .78f + .32f * off, a),
            out = S(1.80f + .55f * off, 3.48f, a);
      float b = pulse(a, .07f, .45f, 2.02f + .35f * off, 3.37f) *
                (.67f + .33f * sinf(a * 9 + spin));
      float x =
          qx + dots[i].x * arrive * fontScale +
          ((3.48f * arrive * (1 - arrive)) * xx + out * (xx + wind * 67)) * s;
      float y = qy + dots[i].y * arrive * fontScale +
                ((3.48f * arrive * (1 - arrive)) * yy + out * (yy + 144)) * s;
      dot(x, y, tip * (b * 316));
      halo(x, y, 2.56f * sz, 2.56f * sz, col * (b * 118));
      if (i % 4 == 1)
        halo(x, y, 10 * sz, 10 * sz, col * (b * 19));
    }
  }
  wake(e.x, a, e.size, col * (fall * .64f + core));
}
EXPORT Pixel *paint(float windGain, float lightGain, float tilt, float eyeClose,
                    float gust, float bow) {
  direct(windGain, lightGain, tilt, eyeClose, gust, bow);
  landscape();
  face();
  for (int i = 0; i < 2; i++) {
    float x = (i ? 853 : 156) * scale, y = (i ? 547 : 484) * scale;
    halo(x, y, 7, 6,
         C{1, .19f, .05f} * (43 * sinf(clockT * T / 2 + i * 1.51f)));
  }
  for (int i = 0; i < count; i++)
    burst(events[i]);
  return pixels;
}
// The inspector uses the same UV field as the image sampler; invert it at
// control points.
static V anchor[19 * 23];
EXPORT V *inspect() {
  for (int row = 0; row < 23; row++)
    for (int col = 0; col < 19; col++) {
      float u = 937 + 39 * col, v = 43 + 39 * row, x = u, y = v;
      for (int n = 0; n < 5; n++) {
        Grid a = warp(x, y);
        x += u - a.u;
        y += v - a.v;
      }
      anchor[row * 19 + col] = {x, y};
    }
  return anchor;
}
