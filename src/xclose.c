/*
 * xclose.c
 * the cross of the window under X11: GLUT destroys the window without asking
 * anything, so its message is taken away before GLUT can read it. The headers
 * of Xlib are only included here, because of the names which they take.
 */

#if !defined(WIN32) && !defined(__EMSCRIPTEN__)

#include <X11/Xlib.h>
#include <X11/Xlibint.h>
#include <GL/glx.h>

static Bool (*usual)(Display *, XEvent *, xEvent *);
static Atom deleteWindow;
static int clicked;

/* called by Xlib for each message; False means that it must be forgotten */

static Bool readMessage(Display * display, XEvent * event, xEvent * wire)
{
    Bool good = usual(display, event, wire);

    if (good && (event->type == ClientMessage) && ((Atom) event->xclient.data.l[0] == deleteWindow))
	{
	clicked = 1;
	return(False);
	}
    return(good);
}

/* once the window exists */

void watchClose(void)
{
    Display * display = glXGetCurrentDisplay();

    if ((display == NULL) || (usual != NULL))
	return;
    deleteWindow = XInternAtom(display, "WM_DELETE_WINDOW", False);
    usual = XESetWireToEvent(display, ClientMessage, readMessage);
}

int closeClicked(void)
{
    int was = clicked;

    clicked = 0;
    return(was);
}

#else

void watchClose(void)
{
}

int closeClicked(void)
{
    return(0);
}

#endif
