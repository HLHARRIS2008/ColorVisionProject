# Normal Color Vision Distinguisher V3.0    

## Description

**version 3.0**

This program takes in 2-5 colors via their RGB values and 1 background RGB value. Then converts it to CIELAB and tells you the difference of the pairs of colors
then it relay you the results and give you the option to print it out in a file in the form of a txt. This new V3.0 also now has changed to the more accurate
CIEDE2000 equation, now simulates full dichromacy (max severity of that color blindness) using a matrix of researched numbers. Now uses classes instead of
overlapped vectors and much more. Curious? See for yourself, check out my code.

## Developer

Hunter Lee Harris

## Example

To run the program, give the following commands:

```
g++ --std=c++11 *.cpp -o cvp
./cvp
```

Here is an example of the program running:

For 2-color mode
```
Welcome to the color difference tester V3!
How many colors would you like to compare? (2-5):
2
Background red (0-255): 
255
Background green (0-255): 
255
Background blue (0-255): 
0
Background: 255 255 0
Is that correct? (y/n): 
Y
Enter one value at a time.
Color 1 red (0-255): 
100
Color 1 green (0-255): 
150
Color 1 blue (0-255): 
175
Color 1 opacity (0-100): 
80
Color 1: 100 150 175 at 80% opacity
Is that correct? (y/n): 
Y
Color 2 red (0-255): 
200 
Color 2 green (0-255): 
205
Color 2 blue (0-255): 
100
Color 2 opacity (0-100): 
57
Color 2: 200 205 100 at 57% opacity
Is that correct? (y/n): 
Y

Results:
(the number is the color difference, called Delta E: higher means easier to tell apart)

Color 1 vs Color 2:
  Typical vision: 28.2544 - EXCELLENT: These colors are VERY different and clearly distinguishable.
  Protanopia: 25.753 - EXCELLENT
  Deuteranopia: 27.0608 - EXCELLENT
  Tritanopia: 30.6266 - EXCELLENT
  Achromatopsia: 14.9977 - EXCELLENT
  Color blind check: PASS - easy to tell apart for every type above.

Would you like to save these results to a file? (y/n): 
Y
Results saved to color_report.txt
```
Example of Input Protection
```
Welcome to the color difference tester V3!
How many colors would you like to compare? (2-5):
1
Please enter a number from 2 to 5.
How many colors would you like to compare? (2-5):
a
That wasn't a number. Please try again.
How many colors would you like to compare? (2-5):
-
That wasn't a number. Please try again.
How many colors would you like to compare? (2-5):
)
That wasn't a number. Please try again.
How many colors would you like to compare? (2-5):
2
Background red (0-255): 
```
