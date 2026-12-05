package com.potatothunder.breakout;

import org.libsdl.app.SDLActivity;

public class BreakoutActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL3", "SDL3_image", "main"};
    }
}
