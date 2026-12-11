/* =============================================================================
 Color.h | Color Difference Tester V3.0
 Hunter Harris | CSCI 111 | Professor Buffardi

 This is the header file for the Color class.

 A Color object is one color the user entered. When it's created it blends itself with
 the background and works out how it looks to each type of vision (typical, protanopia,
 deuteranopia, tritanopia, achromatopsia). Then two Colors can be compared with differenceTo().
============================================================================= */
#ifndef COLOR_H
#define COLOR_H

#include <string>

// The 5 kinds of vision every Color is simulated for. These double as index numbers (0-4) for the arrays inside the class.
const int TYPICAL = 0;
const int PROTANOPIA = 1;     // no working red cones
const int DEUTERANOPIA = 2;   // no working green cones
const int TRITANOPIA = 3;     // no working blue cones
const int ACHROMATOPSIA = 4;  // no color at all (only light and dark)
const int NUM_VISION_TYPES = 5;

// Turns one of the numbers above into its name, like 2 -> "Deuteranopia"
std::string visionName(int visionType);

// CIEDE2000: how different two CIELAB colors look. Replaces the CIE76 formula from V2.0.
// It's declared here (not just in Color.cpp) so it can also be tested on its own by using raw numbers.
double calculateDeltaE2000(double L1, double a1, double b1, double L2, double a2, double b2);

class Color {
public:
  // Constructor: runs when a Color is made. It takes what the user typed plus the background, then does all the blending and converting.
  Color(double inRed, double inGreen, double inBlue, double inOpacity, double bgRed, double bgGreen, double bgBlue);

  // Getters: let other files READ the private values. "const" at the end so the function doesn't change the Color.
  double getRed() const;
  double getGreen() const;
  double getBlue() const;
  double getOpacity() const;

  // How different this color looks from another one for the given vision type (0-4). Returns the CIEDE2000 Delta E.
  // "const Color &other" is pass by reference (no copy is made) and const (it's only read).
  double differenceTo(const Color &other, int visionType) const;

private:
  // The color exactly as the user typed it. Kept so the report can show it.
  double red;
  double green;
  double blue;
  double opacity;

  // The color after blending with the background. This is what the screen actually shows.
  double blendedRed;
  double blendedGreen;
  double blendedBlue;

  // CIELAB values for each vision type. The index is the vision type, so labL[DEUTERANOPIA] is L as seen with deuteranopia.
  double labL[NUM_VISION_TYPES];
  double labA[NUM_VISION_TYPES];
  double labB[NUM_VISION_TYPES];
};

#endif