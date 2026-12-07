#include <windows.h>
#include "macros/patch.h"
#include "nova.h"

// Fix multiple issues with shipyard movies


// Fix incorrect parameter passed when playing the shipyard movie
CALL(0x00494289, _playShipyardMovie); // Selected ship by keypress
CALL(0x004947F3, _playShipyardMovie); // Selected ship by click
void playShipyardMovie(char *name, void *dialog, QDRect *rect) {
    nv_PlayShipyardMovie(name, g_nv_shipyardDialog, rect);
}

CALL(0x0049D843, _initShipyardMovie);
void initShipyardMovie(void *p1, int format, QDRect *rect, int p4, int p5, int p6, int offset, int rowBytes) {
    // Fix output format which was incorrectly set to big endian
    format = 0x4C353535; // 'L555'
    // Update offset to account for the rect's position
    offset += rect->top * rowBytes + rect->left * (g_nv_currentContext->bitmap.bitDepth / 8);
    qt_InitMovie(p1, format, rect, p4, p5, p6, offset, rowBytes);
}

// The dialog loop marks the current dialog as dirty and forces a redraw every 15 ticks in order
// to blink the insertion point just in case the dialog has one. The shipyard does *not* have one,
// so clear the flag when updating the shipyard movie in order to reduce flicker caused by redraws.
CALL(0x0049DA91, _doShipyardMovie);
void doShipyardMovie() {
    g_nv_shipyardDialog->dirty = 0;
    qt_DoMovie(g_nv_shipyardMovie, 0);
}

// Change an unneeded call when drawing the shipyard to update the movie before it copies the movie
// box. This prevents a white placeholder being shown when loading or when other dialogs are on top.
CALL(0x004949E5, _doShipyardMovie);

// Another redraw occurs every 30-60 ticks to see if there's a mission to offer. Pause this if the
// shipyard movie is playing.
CALL(0x00494860, _getTicksIfNoMovie);
int getTicksIfNoMovie() {
    if (g_nv_shipyardMovie != NULL) {
        return 0;
    }
    return nv_GetTicks();
}
