// =============================================================================
// Color Difference Tester V3.0
// Hunter Harris | CSCI 111 | Professor Buffardi
//
// WHAT IT DOES:
// The user enters 2 to 5 colors (RGB plus opacity) and a background color.
// The program reports how different each pair of colors looks, once for typical
// vision and once for each type of color blindness, and rates every result
// (CRITICAL, POOR, GOOD, or EXCELLENT). Results can be saved to a text file.
//
// WHAT'S NEW IN V3.0:
//   1. A Color class (Color.h and Color.cpp) replaces the parallel vectors from V2.0.
//   2. CIEDE2000 replaces CIE76 as the Delta E formula (more accurate).
//   3. Each color is simulated for protanopia, deuteranopia, tritanopia, and
//      achromatopsia using 3x3 matrices.
//   4. The terminal and the file report both show the color blindness results.
//
// HOW IT WORKS (the pipeline each color goes through, inside the Color class):
//   1. Read RGB (0-255) and opacity (0-100%) from the user, with validation.
//   2. Blend the color with the background so transparency is accounted for.
//   3. For each type of vision: apply that vision's matrix, then convert to CIELAB.
//   4. Compare every pair of colors with CIEDE2000, once per type of vision.
//   5. Rate each Delta E using the cutoff constants below.
//
// ATTRIBUTION & CITATION:
// - Delta E cutoffs (1, 2, 10) come from a general guide at
//   https://zschuessler.github.io/DeltaE/learn/ . The author says the ranges
//   come from his own testing and not an official standard, so I treat them
//   as a starting point.
// - The sRGB and CIELAB conversion constants come from the published standards.
// - CIEDE2000 follows Sharma, Wu, and Dalal (2005), "The CIEDE2000 Color-Difference
//   Formula: Implementation Notes, Supplementary Test Data, and Mathematical Observations".
// - The color blindness matrices come from Machado, Oliveira, and Fernandes (2009),
//   "A Physiologically-based Model for Simulation of Color Vision Deficiency".
//   Achromatopsia uses a simple brightness-only matrix I did not take from that paper.
// - Input validation (cin.fail(), cin.clear(), cin.ignore()) is carried over
//   from V1.0 and V2.0.
// - Claude (Anthropic's AI assistant) drafted the CIEDE2000
//   code and the vision simulation code for V3.0. It also helped with the complicated parts of the class. I reviewed and tested them.
// =============================================================================

#include <iostream>
#include <fstream>
#include <vector>
#include <string> 
#include <limits>
#include "Color.h" 
using namespace std;

// Constraints for how many colors the user can use
const int MIN_COLORS = 2;
const int MAX_COLORS = 5;

// Delta E cutoffs between the four ratings:
// below 1 = CRITICAL, 1 up to 2 = POOR, 2 up to 10 = GOOD, 10 and up = EXCELLENT
const double CRITICAL_LIMIT = 1.0;
const double POOR_LIMIT = 2.0;
const double GOOD_LIMIT = 10.0;

// Asks until the user types a number between low and high, then returns it
double inputCheck(string prompt, double low, double high);

// Asks a yes/no question until the user answers y or n. Returns true for yes.
bool yesNoCheck(string prompt);

// Takes a Delta E and returns its rating. If withExplanation is true, the sentence explaining the rating is added.
string rateDifference(double deltaE, bool withExplanation);

// Prints every pair comparison for every vision type to ANY output (screen or file)
void printComparisons(ostream &out, const vector<Color> &colors);

// Saves the original colors, the background, and the comparisons to a file
void fileReport(const vector<Color> &colors, double bgRed, double bgGreen, double bgBlue);

int main() {
  // One vector of Color objects replaces the seven vectors from V2.0.
  // Each Color remembers its own input and its CIELAB values for every vision type.
  vector<Color> colors;

  // Holds ONE color's input at a time; the next color overwrites these
  double red;
  double green;
  double blue;
  double opacity;

  // The background color, entered once and shared by every color
  double bgRed;
  double bgGreen;
  double bgBlue;

  int colorMode = 0;        // how many colors the user wants to compare
  bool bgCorrect = false;   // did the user confirm the background they typed?

  cout << "Welcome to the color difference tester V3!" << endl;

  // inputCheck keeps asking until the answer is a number from 2 to 5
  colorMode = inputCheck("How many colors would you like to compare? (2-5):", MIN_COLORS, MAX_COLORS);

  // Background is entered once and shared by every color.
  // do-while runs at least once, and repeats if the user says it was wrong.
  do {
    bgRed = inputCheck("Background red (0-255): ", 0, 255);
    bgGreen = inputCheck("Background green (0-255): ", 0, 255);
    bgBlue = inputCheck("Background blue (0-255): ", 0, 255);

    cout << "Background: " << bgRed << " " << bgGreen << " " << bgBlue << endl;
    bgCorrect = yesNoCheck("Is that correct? (y/n): ");
    if (!bgCorrect)
    {
      cout << "Okay let's re-enter the background." << endl;
    }
  } while (!bgCorrect);

  cout << "Enter one value at a time." << endl;

  // Loop once per color. i starts at 1 so the prompts say "Color 1", "Color 2" and not "Color 0" and "Color 1".
  for (int i = 1; i <= colorMode; i++)
  {
    bool isCorrect = false;   // this variable is used for logic to check if the user entered their colors the way they wanted.

    // Saying no will only ask for that color again and won't boot you back to the beginning. So for example, Color 3 *restart* Color 3 and not Color 1 *restart* Color 1.
    do {
      red = inputCheck("Color " + to_string(i) + " red (0-255): ", 0, 255);
      green = inputCheck("Color " + to_string(i) + " green (0-255): ", 0, 255);
      blue = inputCheck("Color " + to_string(i) + " blue (0-255): ", 0, 255);
      opacity = inputCheck("Color " + to_string(i) + " opacity (0-100): ", 0, 100);

      cout << "Color " << i << ": " << red << " " << green << " " << blue << " at " << opacity << "% opacity" << endl;
      isCorrect = yesNoCheck("Is that correct? (y/n): ");
      if (!isCorrect)
      {
        cout << "Okay let's re-enter color " << i << "." << endl;
      }
    } while (!isCorrect);

    // Only confirmed values reach this point. Making the Color object do ALL the work:
    // blending, the color blindness simulations, and the CIELAB conversions.
    // Color(...) builds a temporary Color and push_back stores a copy at the end of the vector.
    colors.push_back(Color(red, green, blue, opacity, bgRed, bgGreen, bgBlue));
  }

  cout << endl << "Results:" << endl;
  cout << "(the number is the color difference, called Delta E: higher means easier to tell apart)" << endl << endl;

  // cout is an ostream, so the same function that writes the file report prints to the screen
  printComparisons(cout, colors);

  // Saving is to a file is optional. The file keeps the results after the program closes and can add onto the same file for future runs.
  if (yesNoCheck("Would you like to save these results to a file? (y/n): "))
  {
    fileReport(colors, bgRed, bgGreen, bgBlue);
    cout << "Results saved to color_report.txt" << endl;
  }
  return 0;
}

// Asks the user for a number and does not give up until it is valid.
// A valid number means: it is actually a number AND it is between low and high.
// It returns the number, so the caller gets a guaranteed-good value.
double inputCheck(string prompt, double low, double high) {
  double value = 0;        // variable that stores user input
  bool isValid = false;    // another isValid check for logic

  // this loop always asks at least once, then repeats while the input is bad
  do {
    cout << prompt << endl;
    cin >> value;

    if (cin.fail()) // If the user's input is bad
    {
      cin.clear(); // get cin out of error state
      cin.ignore(numeric_limits<streamsize>::max(), '\n'); // throw away all bad data on that line
      cout << "That wasn't a number. Please try again." << endl;
    }
    else //what happens if it's a number
    {
      // doesn't leak into the next prompt (like a second number or extra text).
      cin.ignore(numeric_limits<streamsize>::max(), '\n');

      // Range check: this one function handles 0-255, 0-100, and 2-5
      // because the limits are passed in as low and high.
      if (value < low || value > high)
      {
        cout << "Please enter a number from " << low << " to " << high << "." << endl;
      }
      else
      {
        isValid = true;   // passed both checks, so the loop can end
      }
    }
  } while (!isValid);
  return value;
}

// Asks a yes/no question until the answer is y or n (upper or lower case).
// Returns true for yes and false for no. Only the first letter is looked at, so "yes" and "no" work too.
bool yesNoCheck(string prompt) {
  char answer;              // the first character the user types
  bool isValid = false;     // another valid logic variable
  bool result = false;      // what gets returned: true = yes, false = no

  do {
    cout << prompt << endl;
    cin >> answer;
    // clear leftover characters like es in yes or o in no, so they don't get read by the next prompt
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (answer == 'y' || answer == 'Y')
    {
      result = true;
      isValid = true;
    }
    else if (answer == 'n' || answer == 'N')
    {
      result = false;
      isValid = true;
    }
    else
    {
      cout << "Please enter y or n." << endl;
    }
  } while (!isValid);
  return result;
}

// Turns a Delta E into a rating. The if/else chain goes from the smallest difference to the largest,
// withExplanation is a bool because only the typical vision line needs the long sentence.
// The color blindness lines are shorter so the report doesn't get too long. Because the output is pretty long as is.
string rateDifference(double deltaE, bool withExplanation) {
  string label;
  string explanation;

  if (deltaE < CRITICAL_LIMIT)
  {
    label = "CRITICAL";
    explanation = "These colors are almost identical. Most people with typical color vision cannot tell them apart.";
  }
  else if (deltaE < POOR_LIMIT)
  {
    label = "POOR";
    explanation = "You would need to look very closely, or place the colors side by side, to tell them apart.";
  }
  else if (deltaE < GOOD_LIMIT)
  {
    label = "GOOD";
    explanation = "These colors are fairly different and easy to tell apart at a glance.";
  }
  else
  {
    label = "EXCELLENT";
    explanation = "These colors are VERY different and clearly distinguishable.";
  }

  if (withExplanation)
  {
    return label + ": " + explanation;
  }
  return label;
}

// Prints every pair of colors, once per type of vision.
// "ostream &out" is pass by reference to an output stream. cout (the screen) and an
// ofstream (a file) are both ostreams, so this one function serves both and the screen
// and the file can never disagree. "const vector<Color> &colors" is pass by reference
// too (no copy of the vector) and const, because the function only reads it.
void printComparisons(ostream &out, const vector<Color> &colors) {
  int count = colors.size();

  // i is the first color of the pair and j is the second.
  // j starts at i + 1, so a color is never compared with itself and
  // the same pair is never compared twice. With 5 colors this makes 10 pairs.
  for (int i = 0; i < count; i++)
  {
    for (int j = i + 1; j < count; j++)
    {
      out << "Color " << i + 1 << " vs Color " << j + 1 << ":" << endl;

      // Names of the vision types where this pair is hard to tell apart (Delta E under POOR_LIMIT)
      string problemTypes = "";

      // Go through all 5 vision types. TYPICAL is 0, so it prints first.
      for (int type = 0; type < NUM_VISION_TYPES; type++)
      {
        double deltaE = colors[i].differenceTo(colors[j], type);

        // Only the typical vision line gets the long explanation
        out << "  " << visionName(type) << ": " << deltaE << " - " << rateDifference(deltaE, type == TYPICAL) << endl;

        // The pair counts as a problem for a color blind user if it is CRITICAL or POOR.
        // TYPICAL is skipped because this check is about color blindness.
        if (type != TYPICAL && deltaE < POOR_LIMIT)
        {
          if (problemTypes != "")
          {
            problemTypes = problemTypes + ", ";
          }
          problemTypes = problemTypes + visionName(type);
        }
      }

      // One summary line so the user doesn't have to read all 5 lines to know if it's safe
      if (problemTypes == "")
      {
        out << "  Color blind check: PASS - easy to tell apart for every type above." << endl;
      }
      else
      {
        out << "  Color blind check: WARNING - hard to tell apart with " << problemTypes << "." << endl;
      }
      out << endl;
    }
  }
}

// Writes the results to color_report.txt.
// The file records the original input (RGB, opacity, background) so a result
// can be reproduced, plus every comparison for every vision type.
void fileReport(const vector<Color> &colors, double bgRed, double bgGreen, double bgBlue) {
  // ios::app means "append": new results go at the END of the file instead of
  // erasing it, so the file becomes a history of every run so I can add on future runs onto the same file without making a new file everytime
  ofstream outFile("color_report.txt", ios::app);

  // If the file couldn't be opened, tell the user instead of silently saving nothing
  if (!outFile)
  {
    cout << "Sorry, the report file could not be opened. Nothing was saved." << endl;
    return;
  }

  int count = colors.size();

  outFile << "==============================" << endl;
  outFile << "Color Difference Report (V3)" << endl;
  outFile << "Background: " << bgRed << " " << bgGreen << " " << bgBlue << endl << endl;

  // list the colors exactly as the user entered them (the getters read the Color's private values)
  outFile << "Colors entered: " << endl;
  for (int i = 0; i < count; i++)
  {
    outFile << "Color " << i + 1 << ": " << colors[i].getRed() << " " << colors[i].getGreen() << " " << colors[i].getBlue() << " at " << colors[i].getOpacity() << "% opacity" << endl;
  }

  outFile << endl << "Comparisons:" << endl;
  printComparisons(outFile, colors);

  outFile << "Note: the color blindness results are simulations of full dichromacy (one cone type missing)," << endl;
  outFile << "plus achromatopsia (no color). Partial color blindness usually" << endl;
  outFile << "falls between the typical vision result and these results." << endl << endl;
  outFile.close();   // close the file so everything is written
}