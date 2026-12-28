# cgpa-calculator

A small CGPA calculator written in C. It runs in the terminal and uses the Thapar grade points.

## What it does

* Add a semester course by course, or just type in your old SGPAs
* Press Enter to skip anything you don't have
* If you repeat a course, only the latest grade counts towards CGPA
* I and X grades are left out
* Shows SGPA for each semester, your CGPA and the percentage (CGPA x 10)
* Tells you the average you need to reach a target CGPA
* Saves everything to grades.txt so you don't have to type it again

## Running it

You need a C compiler. On a Mac, run `xcode-select --install` if you don't have one.

    cc cgpa.c -o cgpa
    ./cgpa

## Grade points

| Grade | A+ | A | A- | B | B- | C | E | F |
|---|---|---|---|---|---|---|---|---|
| Points | 10 | 10 | 9 | 8 | 7 | 6 | 2 | 0 |

Taken from the TIET Academic Regulations (updated March 2026).

## How the CGPA is worked out

Multiply each course's credits by its grade points, add them all up, then divide by the total credits.

For example, a 4 credit A and a 3 credit C give (4 x 10 + 3 x 6) / 7 = 8.29.

## Limits

* A semester entered only as an SGPA can't have single courses replaced later. Enter it course by course if you repeated something from it.
* This isn't an official tool, so check the result against your grade card.
