/* =============================================================================
 Color.cpp | Color Difference Tester V3.0
 Hunter Harris | CSCI 111 | Professor Buffardi

 This file holds the code for everything declared in Color.h:
   1. The constructor: blend with the background -> simulate each type of vision -> convert to CIELAB.
   2. differenceTo(): compares two Colors using CIEDE2000.
   3. The helper functions those two use.

 The big decimals in this file come from published standards (sRGB, CIELAB, CIEDE2000, and the
 Machado et al. 2009 color blindness model), not from numbers I picked. Each group is explained where it's used.
============================================================================= */
#include "Color.h"
#include <cmath>
using namespace std;

// D65 white point: where "daylight white" sits in the XYZ color space (same constants as V2.0) Remember to google it if you want the numbers.
const double WHITE_X = 0.95047;
const double WHITE_Y = 1.0;
const double WHITE_Z = 1.08883;

const double PI = 3.14159265358979323846;

// Color blindness matrices. Each one is a 3x3 grid stored as 9 numbers, row by row:
//   new red   = m[0] * red + m[1] * green + m[2] * blue
//   new green = m[3] * red + m[4] * green + m[5] * blue
//   new blue  = m[6] * red + m[7] * green + m[8] * blue
// The first three come from Machado, Oliveira, and Fernandes (2009), severity 1.0 (full dichromacy, meaning
// no color at all). They are fitted to how real cones respond, which is why the decimals are so long.
// Each row adds up to 1.0, so white and gray look the same to everyone, and only colors change.
// I will admit Claude heavily carried on this since it's both conceptually and physically challenging.
const double PROTAN_MATRIX[9] = {
   0.152286,  1.052583, -0.204868,
   0.114503,  0.786281,  0.099216,
  -0.003882, -0.048116,  1.051998
};
const double DEUTAN_MATRIX[9] = {
   0.367322,  0.860646, -0.227968,
   0.280085,  0.672501,  0.047413,
  -0.011820,  0.042940,  0.968881
};
const double TRITAN_MATRIX[9] = {
   1.255528, -0.076749, -0.178779,
  -0.078411,  0.930809,  0.147602,
   0.004733,  0.691367,  0.303900
};
// Achromatopsia: every channel becomes the brightness of the color, so the result is a shade of gray.
// 0.2126, 0.7152, and 0.0722 are the same sRGB brightness weights as the Y line in the XYZ step below.
// This is a simple model (it ignores that real achromats are also very light sensitive).
const double ACHROMA_MATRIX[9] = {
  0.2126, 0.7152, 0.0722,
  0.2126, 0.7152, 0.0722,
  0.2126, 0.7152, 0.0722
};

// These are only used inside this file, so they are not in Color.h.
double blendChannel(double color, double opacity, double background);
double linearize(double value);
double labF(double t);
double clamp01(double value);
void applyMatrix(const double matrix[9], double r, double g, double b, double &outR, double &outG, double &outB);
void simulateVision(int visionType, double r, double g, double b, double &outR, double &outG, double &outB);
void linearRgbToLab(double linRed, double linGreen, double linBlue, double &L, double &a, double &b);
double toRadians(double degrees);
double hueAngle(double b, double aPrime);

// The parameters have "in" names so they don't clash with the class's own red, green, blue, and opacity.
Color::Color(double inRed, double inGreen, double inBlue, double inOpacity, double bgRed, double bgGreen, double bgBlue) {
  red = inRed;
  green = inGreen;
  blue = inBlue;
  opacity = inOpacity;

  // Step 1: blend with the background first (CIELAB can't store transparency).
  blendedRed = blendChannel(red, opacity, bgRed);
  blendedGreen = blendChannel(green, opacity, bgGreen);
  blendedBlue = blendChannel(blue, opacity, bgBlue);

  // Step 2: undo the screen's gamma curve. The color blindness matrices only work on linear light, not on the stored 0-255 numbers.
  double linRed = linearize(blendedRed / 255.0);
  double linGreen = linearize(blendedGreen / 255.0);
  double linBlue = linearize(blendedBlue / 255.0);

  // Step 3: for each type of vision, change the color to how that person sees it, then convert to CIELAB.
  // The Lab values go straight into the arrays (passed by reference), at the position for that vision type.
  for (int type = 0; type < NUM_VISION_TYPES; type++)
  {
    double simRed, simGreen, simBlue;
    simulateVision(type, linRed, linGreen, linBlue, simRed, simGreen, simBlue);
    linearRgbToLab(simRed, simGreen, simBlue, labL[type], labA[type], labB[type]);
  }
}

double Color::getRed() const { return red; }
double Color::getGreen() const { return green; }
double Color::getBlue() const { return blue; }
double Color::getOpacity() const { return opacity; }

// Both colors are looked up at the SAME index (the vision type), so this compares how they look to that kind of vision.
// A function inside a class can read the private values of another object of the same class, which is why other.labL works.
double Color::differenceTo(const Color &other, int visionType) const {
  return calculateDeltaE2000(labL[visionType], labA[visionType], labB[visionType],
  other.labL[visionType], other.labA[visionType], other.labB[visionType]);
}

string visionName(int visionType) {
  if (visionType == PROTANOPIA)
  {
    return "Protanopia";
  }
  else if (visionType == DEUTERANOPIA)
  {
    return "Deuteranopia";
  }
  else if (visionType == TRITANOPIA)
  {
    return "Tritanopia";
  }
  else if (visionType == ACHROMATOPSIA)
  {
    return "Achromatopsia";
  }
  return "Typical vision";
}

// Handles transparency for ONE channel: opacity * color + (1 - opacity) * background. Same as V2.0.
double blendChannel(double color, double opacity, double background) {
  double alpha = opacity / 100.0;
  return alpha * color + (1.0 - alpha) * background;
}

// Undoes the sRGB gamma curve (same as V2.0). Takes a channel scaled 0-1 and returns it as linear light.
// 0.04045 / 12.92: very dark values use a straight line. 0.055 / 1.055 / 2.4: the curve for everything else. All from the sRGB standard.
double linearize(double value) {
  if (value <= 0.04045)
  {
    return value / 12.92;
  }
  else
  {
    return pow((value + 0.055) / 1.055, 2.4);
  }
}

// The CIE's lightness function (same as V2.0). Cube root for normal values, a straight line for very dark ones.
// 0.008856 is (6/29) cubed, and 7.787 and 16/116 make the line meet the cube root with no jump.
double labF(double t) {
  if (t > 0.008856)
  {
    return pow(t, 1.0 / 3.0);
  }
  else
  {
    return 7.787 * t + 16.0 / 116.0;
  }
}

// The matrices can push a channel a little below 0 or above 1 (some of their numbers are negative).
// A real screen can't show that, so it gets cut back to the nearest allowed value.
double clamp01(double value) {
  if (value < 0.0)
  {
    return 0.0;
  }
  if (value > 1.0)
  {
    return 1.0;
  }
  return value;
}

// Multiplies the color (r, g, b) by a 3x3 matrix. The matrix is an array of 9 numbers, so it is passed by reference automatically (arrays always are).
// The results go back through the reference parameters outR, outG, and outB.
void applyMatrix(const double matrix[9], double r, double g, double b, double &outR, double &outG, double &outB) {
  outR = matrix[0] * r + matrix[1] * g + matrix[2] * b;
  outG = matrix[3] * r + matrix[4] * g + matrix[5] * b;
  outB = matrix[6] * r + matrix[7] * g + matrix[8] * b;
}

// Picks the matrix for the vision type and applies it. Typical vision means no change.
void simulateVision(int visionType, double r, double g, double b, double &outR, double &outG, double &outB) {
  if (visionType == PROTANOPIA)
  {
    applyMatrix(PROTAN_MATRIX, r, g, b, outR, outG, outB);
  }
  else if (visionType == DEUTERANOPIA)
  {
    applyMatrix(DEUTAN_MATRIX, r, g, b, outR, outG, outB);
  }
  else if (visionType == TRITANOPIA)
  {
    applyMatrix(TRITAN_MATRIX, r, g, b, outR, outG, outB);
  }
  else if (visionType == ACHROMATOPSIA)
  {
    applyMatrix(ACHROMA_MATRIX, r, g, b, outR, outG, outB);
  }
  else
  {
    outR = r;
    outG = g;
    outB = b;
  }
  outR = clamp01(outR);
  outG = clamp01(outG);
  outB = clamp01(outB);
}

// Linear RGB (0-1) to CIELAB. This is V2.0's convert_to_CIELAB minus the first two steps (scaling and linearize),
// because the Color constructor already did those before the color blindness matrix. L, a, and b are pass by reference.
void linearRgbToLab(double linRed, double linGreen, double linBlue, double &L, double &a, double &b) {
  // Linear RGB to XYZ (sRGB standard weights, rounded to 4 digits). Each row adds up to the white point, so white lands on it.
  double x = 0.4124 * linRed + 0.3576 * linGreen + 0.1805 * linBlue;
  double y = 0.2126 * linRed + 0.7152 * linGreen + 0.0722 * linBlue;
  double z = 0.0193 * linRed + 0.1192 * linGreen + 0.9505 * linBlue;

  // Measure relative to white, then apply the CIE lightness function.
  double fx = labF(x / WHITE_X);
  double fy = labF(y / WHITE_Y);
  double fz = labF(z / WHITE_Z);

  // The CIE's scaling constants: black gives L = 0, white gives L = 100, and a and b land roughly between -128 and +127.
  L = 116.0 * fy - 16.0;
  a = 500.0 * (fx - fy);
  b = 200.0 * (fy - fz);
}

double toRadians(double degrees) {
  return degrees * PI / 180.0;
}

// The angle (0 to 360 degrees) of the point (aPrime, b) on the a/b color wheel. This is the color's "hue".
// A gray has a = 0 and b = 0, so it has no hue and the angle is defined as 0.
double hueAngle(double b, double aPrime) {
  if (b == 0.0 && aPrime == 0.0)
  {
    return 0.0;
  }
  double degrees = atan2(b, aPrime) * 180.0 / PI;
  if (degrees < 0.0)
  {
    degrees = degrees + 360.0;
  }
  return degrees;
}

// CIEDE2000 color difference, following the steps in Sharma, Wu, and Dalal (2005).
// It's the CIE76 distance from V2.0 plus corrections for places where straight distance in Lab looks wrong to people:
//   - very dark and very light colors, so the lightness difference is weighted by how light the colors are (SL)
//   - very saturated colors, which CIE76 exaggerated (SC, and the G adjustment to a)
//   - blues, where the formula needs a special rotation term (RT)
// The decimals (0.17, 0.24, 0.32, 0.20, 0.015, 0.045, 25, 275, and so on) were fitted by the CIE to real color-matching experiments, so they don't have a simple derivation.
// kL, kC, and kH are 1 in standard use, so they are left out.
double calculateDeltaE2000(double L1, double a1, double b1, double L2, double a2, double b2) {
  const double POW25_7 = pow(25.0, 7);   // 25^7, used twice below

  // Chroma (how colorful) of each color, and their average.
  double C1 = sqrt(a1 * a1 + b1 * b1);
  double C2 = sqrt(a2 * a2 + b2 * b2);
  double Cbar = (C1 + C2) / 2.0;

  // G stretches the a axis for dull colors, which fixes a known problem with CIELAB near gray. Then a' (a prime) replaces a.
  double Cbar7 = pow(Cbar, 7);
  double G = 0.5 * (1.0 - sqrt(Cbar7 / (Cbar7 + POW25_7)));
  double a1p = (1.0 + G) * a1;
  double a2p = (1.0 + G) * a2;

  // New chroma and hue angle using a'.
  double C1p = sqrt(a1p * a1p + b1 * b1);
  double C2p = sqrt(a2p * a2p + b2 * b2);
  double h1p = hueAngle(b1, a1p);
  double h2p = hueAngle(b2, a2p);

  // Differences in lightness, chroma, and hue.
  double dLp = L2 - L1;
  double dCp = C2p - C1p;

  // The hue angle difference has to take the SHORT way around the circle (never more than 180 degrees).
  // If either color is gray (chroma 0), hue has no meaning, so the difference is 0.
  double dhp = 0.0;
  if (C1p * C2p != 0.0)
  {
    dhp = h2p - h1p;
    if (dhp > 180.0)
    {
      dhp = dhp - 360.0;
    }
    else if (dhp < -180.0)
    {
      dhp = dhp + 360.0;
    }
  }
  double dHp = 2.0 * sqrt(C1p * C2p) * sin(toRadians(dhp / 2.0));

  // Averages of lightness, chroma, and hue. The average hue also has to handle the wraparound at 360 degrees
  // (the average of 350 and 10 degrees is 0, not 180).
  double Lbarp = (L1 + L2) / 2.0;
  double Cbarp = (C1p + C2p) / 2.0;
  double hbarp = h1p + h2p;
  if (C1p * C2p != 0.0)
  {
    if (fabs(h1p - h2p) <= 180.0)
    {
      hbarp = (h1p + h2p) / 2.0;
    }
    else if (h1p + h2p < 360.0)
    {
      hbarp = (h1p + h2p + 360.0) / 2.0;
    }
    else
    {
      hbarp = (h1p + h2p - 360.0) / 2.0;
    }
  }

  // T adjusts for how our eyes see some hues as more different than others.
  double T = 1.0 - 0.17 * cos(toRadians(hbarp - 30.0))
  + 0.24 * cos(toRadians(2.0 * hbarp))
  + 0.32 * cos(toRadians(3.0 * hbarp + 6.0))
  - 0.20 * cos(toRadians(4.0 * hbarp - 63.0));

  // The blue region rotation term: only matters around a hue of 275 degrees (blue), and it fades out quickly (the exp).
  double dTheta = 30.0 * exp(-pow((hbarp - 275.0) / 25.0, 2));
  double Cbarp7 = pow(Cbarp, 7);
  double RC = 2.0 * sqrt(Cbarp7 / (Cbarp7 + POW25_7));
  double RT = -sin(toRadians(2.0 * dTheta)) * RC;

  // Weights that scale each difference. A difference counts for less when colors are very colorful, and for less in the middle lightness range.
  double SL = 1.0 + (0.015 * pow(Lbarp - 50.0, 2)) / sqrt(20.0 + pow(Lbarp - 50.0, 2));
  double SC = 1.0 + 0.045 * Cbarp;
  double SH = 1.0 + 0.015 * Cbarp * T;

  // Put it together: a distance formula on the three weighted differences, plus the blue rotation term.
  double lightnessTerm = dLp / SL;
  double chromaTerm = dCp / SC;
  double hueTerm = dHp / SH;
  return sqrt(lightnessTerm * lightnessTerm + chromaTerm * chromaTerm + hueTerm * hueTerm + RT * chromaTerm * hueTerm);
}