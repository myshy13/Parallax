#include "Cutscene/track.hpp"
#include "Camera/viewpoint.hpp"
#include <raymath.h>

// speed through a key; zero if the motion turns around, so it never overshoots
static float keySpeed(float in, float out) {
  return in * out > 0 ? 2 * in * out / (in + out) : 0;
}

// cubic Hermite from a to b; a smooth first or last key has zero speed
static float curve(float before, float a, float b, float after,
                   const Spans &spans, float u) {
  float speed = (b - a) / spans.across;
  float in    = spans.before > 0 ? (a - before) / spans.before : 0.f;
  float out   = spans.after > 0 ? (after - b) / spans.after : 0.f;
  float m0    = (spans.sharpStart ? speed : keySpeed(in, speed)) * spans.across;
  float m1    = (spans.sharpEnd ? speed : keySpeed(speed, out)) * spans.across;

  float u2 = u * u;
  float u3 = u2 * u;
  return (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * m0 +
         (-2 * u3 + 3 * u2) * b + (u3 - u2) * m1;
}

// q and -q are the same rotation; pick the one nearer to reference
static Quaternion nearest(const Quaternion &q, const Quaternion &reference) {
  float dot = q.x * reference.x + q.y * reference.y + q.z * reference.z +
              q.w * reference.w;
  return dot < 0 ? Quaternion{-q.x, -q.y, -q.z, -q.w} : q;
}

Vector3 blend(const Vector3 &before, const Vector3 &a, const Vector3 &b,
              const Vector3 &after, const Spans &spans, float u) {
  return {curve(before.x, a.x, b.x, after.x, spans, u),
          curve(before.y, a.y, b.y, after.y, spans, u),
          curve(before.z, a.z, b.z, after.z, spans, u)};
}

Quaternion blend(const Quaternion &before, const Quaternion &a,
                 const Quaternion &b, const Quaternion &after,
                 const Spans &spans, float u) {
  Quaternion q0 = nearest(before, a);
  Quaternion q2 = nearest(b, a);
  Quaternion q3 = nearest(after, q2);
  return QuaternionNormalize({curve(q0.x, a.x, q2.x, q3.x, spans, u),
                              curve(q0.y, a.y, q2.y, q3.y, spans, u),
                              curve(q0.z, a.z, q2.z, q3.z, spans, u),
                              curve(q0.w, a.w, q2.w, q3.w, spans, u)});
}

// one colour channel along the curve, kept inside 0-255
static unsigned char channel(unsigned char before, unsigned char a,
                             unsigned char b, unsigned char after,
                             const Spans &spans, float u) {
  float v = curve(before, a, b, after, spans, u);
  return static_cast<unsigned char>(Clamp(v, 0.0f, 255.0f) + 0.5f);
}

static Color blend(const Color &before, const Color &a, const Color &b,
                   const Color &after, const Spans &spans, float u) {
  return {channel(before.r, a.r, b.r, after.r, spans, u),
          channel(before.g, a.g, b.g, after.g, spans, u),
          channel(before.b, a.b, b.b, after.b, spans, u),
          channel(before.a, a.a, b.a, after.a, spans, u)};
}

Viewpoint blend(const Viewpoint &before, const Viewpoint &a, const Viewpoint &b,
                const Viewpoint &after, const Spans &spans, float u) {
  Spans smoothSpans      = spans;
  smoothSpans.sharpStart = false;
  smoothSpans.sharpEnd   = false;
  return {
      blend(before.position, a.position, b.position, after.position, spans, u),
      blend(before.rotation, a.rotation, b.rotation, after.rotation,
            smoothSpans, u),
      blend(before.tint, a.tint, b.tint, after.tint, smoothSpans, u)};
}
