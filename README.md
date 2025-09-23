# "The Power of Money"

## Author:

Cheyu Tu

## Design:

You’re the 12th out of 12 in class. Only the top 6 survive the exam to high school. Studying won’t save you now… but you’ve got $1000. Time to spend it wisely.

## Text Drawing:

(TODO: how does the text drawing in this game work? Is text precomputed? Rendered at runtime? What files or utilities are involved?)
Text rendered at runtime, not precomputed.

Font Loading: 
FontFT.hpp/cpp use FreeType to load the font file (SUSEMono-VariableFont_wght.ttf), set pixel size, and create OpenGL textures for glyph for every character we draw.

Shaping:
TextHB.hpp/cpp use HarfBuzz to shape UTF-8 string, and produces glyph indices.

Rendering:
In PlayMode.cpp, draw_shaped_text takes the HarfBuzz output and uses FreeType’s glyph textures to draw quads for each character.

## Choices:

(TODO: how does the game store choices and narrative? How are they authored? Anything nifty you want to point out?)

The narrative and branching logic are written in a plain text file (text.txt).

Pages (see struct in Page.hpp)
Each Page represents a scene. It has an id, title, description, and lists of options, commands, and texts.

Options:
Options look like Option[1,{to(3)}]: Student 3 (press 1).
Each has:

A key of the button the player presses.

A series of command to run when the option is selected, such as get(money,-50) or to(3).

A label i.e. what the player sees.

The {} blocks in options contains the commands to run. Types of commands include:

1. get(var,delta) to change a variable, 

2. set(var,val), or 

3. to(id) to move to another page. 

Conditionals (If[...]) are used for calculating game state.

## Authoring:
I wrote the scenes in text.txt. Authors can simply write new pages in the text file.

## Screen Shot:

![Screen Shot](screenshot.png)

## How To Play:

You'll start at the classroom scene. You start with 1000 dollars and an expected rank of 12.

You can follow the instructions to press corresponding keys to interact with students, the grader, or the proctor.

You can bribe them to help your ranking.

Remember that during the exam, you can only copy from the person sitting next to you.

## Sources:

https://fonts.google.com/specimen/SUSE+Mono

## Credit:

Used ChatGPT to slightly improve the description from my text.txt. I wrote the text by myself first.

This game was built with [NEST](NEST.md).

Run `node Maekfile.js && dist/game` in terminal to start the game.