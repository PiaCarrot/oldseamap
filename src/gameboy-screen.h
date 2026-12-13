#ifndef GAME_BOY_SCREEN_H
#define GAME_BOY_SCREEN_H

class Game_Boy_Screen {
private:
	static int _x, _y, _w, _h;
public:
	inline static bool resize(int x, int y, int w, int h) {
        bool changed=x!=_x || y!=_y || w!=_w || h!=_h;
        _x=x;_y=y;_w=w;_h=h;return changed;
    }
	static void draw(void);
};

#endif
