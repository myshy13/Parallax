#include "Cutscene/track.hpp"
#include <iostream>
#include <raylib.h>
#include <string>

int main() {
  int failedTests{0};

  auto test = [&](bool condition, const std::string &name) {
    if (!condition) {
      failedTests++;
      std::cerr << "FAILURE: " << name << "\n";
    } else {
      std::cerr << "SUCCEED: " << name << "\n";
    }
  };

  Track<Vector3> track;
  track.add(1, Vector3{0, 0, 0});
  track.add(3, Vector3{10, 0, 0});

  test(track.sample(0).x == 0, "Out of range track test (-)");
  test(track.sample(4).x == 10, "Out of range track test (+)");
  test(track.sample(2).x == 5, "Midpoint Track test");
  test(track.sample(1.5f).x < 2.5f, "Gentle start");

  // a fast segment into a slow one, as in the start cutscene
  Track<Vector3> flight;
  flight.add(3, Vector3{-200, 0, 0});
  flight.add(5, Vector3{-600, 0, 0});
  flight.add(7, Vector3{-650, 0, 0});

  bool overshot = false;
  for (float t = 3; t <= 7; t += 0.01f)
    if (flight.sample(t).x < -650.01f) overshot = true;
  test(!overshot, "No overshoot");

  float speedIn  = (flight.sample(5).x - flight.sample(4.99f).x) / 0.01f;
  float speedOut = (flight.sample(5.01f).x - flight.sample(5).x) / 0.01f;
  test(speedIn - speedOut < 5 && speedOut - speedIn < 5, "Same speed at a key");

  if (failedTests > 0) {
    std::cout << "Total failed: " << failedTests << "\n";
    return 1;
  }
  std::cout << "SUCCESS\n";
  return 0;
}
