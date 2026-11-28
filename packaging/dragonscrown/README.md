## Notes

Thanks to Vanillaware and Atlus for the game. The runtime loads the PS Vita executable and runs it natively, with the Vita's system libraries reimplemented on SDL2 and OpenGL ES. Shader translation comes from [Vita3K](https://vita3k.org/), and ATRAC9 decoding from [LibAtrac9](https://github.com/Thealexbarney/LibAtrac9).

You need your own decrypted copy of the PS Vita game (PCSE00019). Copy its contents into `dragonscrown/gamedata`, so that `dragonscrown/gamedata/eboot.bin` exists.

Needs OpenGL ES 3.1. Saves go to `dragonscrown/save`.

## Controls

The buttons work as on the PS Vita, by position: the bottom face button is Cross, the right one Circle, the left one Square and the top one Triangle.

| Button | Vita button |
|--|--|
|D-pad / Left stick|D-pad / Left stick|
|Right stick|Right stick|
|A (bottom) / B (right) / X (left) / Y (top)|Cross / Circle / Square / Triangle|
|L1 / R1|L / R|
|Select / Start|Select / Start|
|Select + Start|Quit|

There is no touch screen, so touch controls are not available.
