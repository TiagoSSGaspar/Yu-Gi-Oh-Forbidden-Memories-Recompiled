/* Where the system's OpenGL is GLES (Android), besides present_pass.c: the
 * desktop presenter there and in sdl.c calls desktop GL's fixed function
 * (glBegin, glOrtho, the matrix stack), which GLES does not have. That path
 * is never taken there, since Platform_HasDesktopGL() is 0 and sdl.c shows
 * the picture through the SDL renderer's OpenGL ES context instead; these
 * only complete the link. */
#ifdef __ANDROID__
#include <SDL3/SDL_opengl.h>

void APIENTRY glBegin(GLenum mode) { (void)mode; }
void APIENTRY glEnd(void) {}
void APIENTRY glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { (void)r; (void)g; (void)b; (void)a; }
void APIENTRY glTexCoord2f(GLfloat s, GLfloat t) { (void)s; (void)t; }
void APIENTRY glVertex2f(GLfloat x, GLfloat y) { (void)x; (void)y; }
void APIENTRY glMatrixMode(GLenum mode) { (void)mode; }
void APIENTRY glLoadIdentity(void) {}
void APIENTRY glPushMatrix(void) {}
void APIENTRY glPopMatrix(void) {}
void APIENTRY glOrtho(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f)
{
    (void)l; (void)r; (void)b; (void)t; (void)n; (void)f;
}
#endif
