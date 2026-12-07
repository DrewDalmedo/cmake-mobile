package com.example.hellosdl;

import org.libsdl.app.SDLActivity;

/**
 * The app's only activity. SDLActivity does all the work: it loads libSDL3.so
 * and libmain.so (the two libraries the top-level CMakeLists.txt builds for
 * Android) and then calls SDL_main() in libmain.so.
 *
 * Subclassing gives the app an activity in its own package, and a place to
 * override SDLActivity's behaviour if you ever need to.
 */
public class MainActivity extends SDLActivity {
}
