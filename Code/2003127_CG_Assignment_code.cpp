/*=====================================================================
 |  RASTER CLIP STUDIO
 |  Course  : CSE 4201 - Computer Graphics
 |  Dept.   : Computer Science & Engineering, RUET
 |
 |  Interactive 2D application demonstrating:
 |   1. Slope-independent MIDPOINT LINE ALGORITHM (Bresenham family),
 |      valid in all 8 octants, with an on-screen STEP LOG that shows
 |      the decision variable d and the selected pixel (E / N / NE).
 |   2. COHEN-SUTHERLAND line clipping with 4-bit region codes
 |      (outcodes) displayed at both endpoints.
 |
 |  Requirement mapping:
 |   R1  Mouse / typed endpoint input, typed or mouse clip window,
 |       raster-like pixel grid with axis labels.
 |   R2  Midpoint algorithm for every octant; pixels drawn as cells;
 |       pixel coordinates + d + E/NE choice logged on screen and in
 |       the terminal.
 |   R3  Cohen-Sutherland clipping; original line (red reference +
 |       blue raster), window (black), clipped result (green raster);
 |       outcodes shown beside P1 and P2.
 |   R4  8 preset test cases on keys 1-8, reset key, legend, labels.
 |   R5  Creative: step-by-step animation of the decision variable,
 |       live step-log panel, pixel hover info, multiple-line mode,
 |       screenshot export, clean themed interface.
 |
 |  Build (Linux)  : g++ RasterClipStudio.cpp -o raster -lglut -lGLU -lGL
 |  Build (Windows): g++ RasterClipStudio.cpp -o raster.exe -lfreeglut -lopengl32 -lglu32
 |  Run            : ./raster      (keep the terminal visible for logs)
 *====================================================================*/

#include <GL/glut.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <vector>
#include <string>
#include <iostream>
using namespace std;

/*--------------------------------------------------------------------
 |  LAYOUT CONFIGURATION
 |  The window is divided into fixed, non-overlapping bands:
 |    [top band]    legend + status + animation text
 |    [grid area]   raster pixel grid (left)  |  step-log panel (right)
 |    [bottom band] two help lines + hover information
 *-------------------------------------------------------------------*/
const int WIN_W   = 1280;        // logical window width
const int WIN_H   = 780;         // logical window height
const int CELL    = 13;          // size of one logical "pixel" cell
const int GRID_W  = 72;          // grid width  in cells
const int GRID_H  = 46;          // grid height in cells
const int OX      = 42;          // grid left offset
const int OY      = 72;          // grid bottom offset (above help band)
const int PANEL_X = OX + GRID_W * CELL + 20;   // step-log panel left edge
inline int gridTop() { return OY + GRID_H * CELL; }

/* Region-code bit masks (Cohen-Sutherland) */
const int INSIDE = 0;  // 0000
const int LEFT   = 1;  // 0001
const int RIGHT  = 2;  // 0010
const int BOTTOM = 4;  // 0100
const int TOP    = 8;  // 1000

/*--------------------------------------------------------------------
 |  DATA STRUCTURES
 *-------------------------------------------------------------------*/
/* One rasterized pixel together with the decision variable value that
 * was TESTED to select it, and the choice that was made:
 *  'S' start pixel, 'E' East, 'N' North, 'D' diagonal (NE)          */
struct Pixel { int x, y, d; char pick; };
struct Seg   { int x1, y1, x2, y2; };

vector<Seg> lines;                              // multiple-line mode (R5)

/* clipping window in grid units */
float xminw = 18, yminw = 12, xmaxw = 55, ymaxw = 38;

/* interaction state */
enum Mode { MODE_LINE, MODE_WINDOW };
Mode mode       = MODE_LINE;
int  clickCount = 0;
int  tmpX = 0, tmpY = 0;
bool showGrid = true, showHelp = true;
int  hoverX = -1, hoverY = -1;                  // pixel hover info (R5)
int  currentCase = 0;                           // active preset number

/* step-by-step animation of the LAST line (R5) */
bool animMode = false, playing = false;
int  animStep = 0;

/*====================================================================
 |  1.  SLOPE-INDEPENDENT MIDPOINT LINE ALGORITHM (all 8 octants)
 |
 |  Theory (Schaum's Outline of Computer Graphics, Ch. 3):
 |  Gentle case (|dy| <= |dx|): the next pixel is E(x+1, y) or
 |  NE(x+1, y+1). The implicit line function is evaluated at the
 |  midpoint M(x+1, y+1/2), giving the integer decision variable:
 |      d0  = 2*dy - dx
 |      dE  = 2*dy            (d <= 0  -> midpoint above line -> E )
 |      dNE = 2*(dy - dx)     (d  > 0  -> midpoint below line -> NE)
 |  Steep case (|dy| > |dx|): the roles of x and y are swapped, so the
 |  candidates are N and NE. Sign variables sx, sy generalize the same
 |  loop to every octant, including horizontal and vertical lines.
 *===================================================================*/
void midpointLine(int x1, int y1, int x2, int y2, vector<Pixel> &out)
{
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x2 >= x1) ? 1 : -1;               // step direction in x
    int sy = (y2 >= y1) ? 1 : -1;               // step direction in y
    int x = x1, y = y1;

    if (dx >= dy)                                /* gentle: |m| <= 1   */
    {
        int d   = 2 * dy - dx;                   // initial decision var
        int dE  = 2 * dy;
        int dNE = 2 * (dy - dx);
        out.push_back({x, y, d, 'S'});
        while (x != x2)
        {
            int tested = d;                      // value used to decide
            x += sx;
            char pick;
            if (d <= 0) { d += dE; pick = 'E'; }        // choose E
            else        { y += sy; d += dNE; pick = 'D'; } // choose NE
            out.push_back({x, y, tested, pick});
        }
    }
    else                                         /* steep: |m| > 1     */
    {
        int d   = 2 * dx - dy;                   // x and y roles swapped
        int dE  = 2 * dx;
        int dNE = 2 * (dx - dy);
        out.push_back({x, y, d, 'S'});
        while (y != y2)
        {
            int tested = d;
            y += sy;
            char pick;
            if (d <= 0) { d += dE; pick = 'N'; }        // choose N
            else        { x += sx; d += dNE; pick = 'D'; } // choose NE
            out.push_back({x, y, tested, pick});
        }
    }
}

const char *pickName(char p)
{
    switch (p) {
        case 'E': return "E";
        case 'N': return "N";
        case 'D': return "NE";
        default : return "--";   // start pixel
    }
}

/*====================================================================
 |  2.  COHEN-SUTHERLAND LINE CLIPPING
 |     (Schaum's Outline, Ch. 5 - Two-Dimensional Viewing & Clipping)
 *===================================================================*/
int computeCode(float x, float y)
{
    int code = INSIDE;
    if      (x < xminw) code |= LEFT;
    else if (x > xmaxw) code |= RIGHT;
    if      (y < yminw) code |= BOTTOM;
    else if (y > ymaxw) code |= TOP;
    return code;
}

string codeToString(int c)                       // 4-bit binary TBRL
{
    string s;
    for (int b = 3; b >= 0; b--) s += ((c >> b) & 1) ? '1' : '0';
    return s;
}

/* Clips (x1,y1)-(x2,y2) against the global window in-place.
 * Returns true if any portion of the line is visible.               */
bool cohenSutherlandClip(float &x1, float &y1, float &x2, float &y2)
{
    int code1 = computeCode(x1, y1);
    int code2 = computeCode(x2, y2);

    while (true)
    {
        if (!(code1 | code2)) return true;       // trivial accept
        if (code1 & code2)    return false;      // trivial reject

        int   codeOut = code1 ? code1 : code2;   // an outside endpoint
        float x = 0, y = 0;

        if (codeOut & TOP) {                     // intersect y = ymax
            x = x1 + (x2 - x1) * (ymaxw - y1) / (y2 - y1);  y = ymaxw;
        } else if (codeOut & BOTTOM) {           // intersect y = ymin
            x = x1 + (x2 - x1) * (yminw - y1) / (y2 - y1);  y = yminw;
        } else if (codeOut & RIGHT) {            // intersect x = xmax
            y = y1 + (y2 - y1) * (xmaxw - x1) / (x2 - x1);  x = xmaxw;
        } else {                                 // LEFT: intersect x = xmin
            y = y1 + (y2 - y1) * (xminw - x1) / (x2 - x1);  x = xminw;
        }

        if (codeOut == code1) { x1 = x; y1 = y; code1 = computeCode(x1, y1); }
        else                  { x2 = x; y2 = y; code2 = computeCode(x2, y2); }
    }
}

/*--------------------------------------------------------------------
 |  DRAWING HELPERS
 *-------------------------------------------------------------------*/
float cx(float gx) { return OX + gx * CELL + CELL * 0.5f; }   // cell centre
float cy(float gy) { return OY + gy * CELL + CELL * 0.5f; }

void drawText(float x, float y, const string &s,
              void *font = GLUT_BITMAP_HELVETICA_18)
{
    glRasterPos2f(x, y);
    for (size_t i = 0; i < s.size(); i++) glutBitmapCharacter(font, s[i]);
}

void drawCell(int gx, int gy)                    // one rasterized pixel
{
    if (gx < 0 || gy < 0 || gx >= GRID_W || gy >= GRID_H) return;
    float x = OX + gx * CELL, y = OY + gy * CELL;
    glRectf(x + 1.5f, y + 1.5f, x + CELL - 1.5f, y + CELL - 1.5f);
}

void drawGrid()
{
    glColor3f(0.90f, 0.90f, 0.94f);
    glBegin(GL_LINES);
    for (int i = 0; i <= GRID_W; i++) {
        glVertex2f(OX + i * CELL, OY);
        glVertex2f(OX + i * CELL, (float)gridTop());
    }
    for (int j = 0; j <= GRID_H; j++) {
        glVertex2f(OX, OY + j * CELL);
        glVertex2f(OX + GRID_W * CELL, OY + j * CELL);
    }
    glEnd();

    glColor3f(0.35f, 0.35f, 0.40f);              // axis tick labels
    for (int i = 0; i <= GRID_W; i += 10)
        drawText(OX + i * CELL - 6, OY - 18, to_string(i),
                 GLUT_BITMAP_HELVETICA_12);
    for (int j = 0; j <= GRID_H; j += 10)
        drawText(OX - 30, OY + j * CELL - 5, to_string(j),
                 GLUT_BITMAP_HELVETICA_12);
}

void drawClipWindow()
{
    glLineWidth(3.0f);
    glColor3f(0.12f, 0.12f, 0.12f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(cx(xminw), cy(yminw));
        glVertex2f(cx(xmaxw), cy(yminw));
        glVertex2f(cx(xmaxw), cy(ymaxw));
        glVertex2f(cx(xminw), cy(ymaxw));
    glEnd();
    glLineWidth(1.0f);

    char buf[96];
    sprintf(buf, "Clip window  xmin=%.0f  ymin=%.0f  xmax=%.0f  ymax=%.0f",
            xminw, yminw, xmaxw, ymaxw);
    drawText(cx(xminw), cy(ymaxw) + 10, buf, GLUT_BITMAP_HELVETICA_12);
}

void drawLegend()                                /* top band, row 1 */
{
    float x = OX, y = WIN_H - 28;
    struct { float r, g, b; const char *t; } L[] = {
        {0.35f, 0.55f, 0.95f, "Raster pixels (original)"},
        {0.10f, 0.65f, 0.25f, "Clipped pixels"},
        {0.85f, 0.15f, 0.15f, "Reference line"},
        {0.12f, 0.12f, 0.12f, "Clip window"},
        {0.55f, 0.00f, 0.55f, "Outcodes"}
    };
    for (int i = 0; i < 5; i++) {
        glColor3f(L[i].r, L[i].g, L[i].b);
        glRectf(x, y, x + 16, y + 16);
        glColor3f(0.10f, 0.10f, 0.10f);
        drawText(x + 22, y + 3, L[i].t);
        x += 22 + 9.5f * strlen(L[i].t) + 36;
    }
}

/* live step-log panel on the right (R2 + R5 creative feature) */
void drawStepPanel(const vector<Pixel> &px, int shown)
{
    glColor3f(0.10f, 0.10f, 0.20f);
    drawText(PANEL_X, gridTop() - 16, "Midpoint Step Log");
    drawText(PANEL_X, gridTop() - 40, "  k   pixel(x,y)    d   pick",
             GLUT_BITMAP_9_BY_15);

    const int rows  = 30;                        // visible rows
    int end   = shown;
    int start = max(0, end - rows);
    float y = gridTop() - 62;

    for (int i = start; i < end; i++) {
        char buf[64];
        sprintf(buf, "%3d   (%2d,%2d)   %4d   %s",
                i, px[i].x, px[i].y, px[i].d, pickName(px[i].pick));
        glColor3f(i == end - 1 ? 0.0f : 0.25f,
                  i == end - 1 ? 0.4f : 0.25f,
                  i == end - 1 ? 0.8f : 0.30f);  // highlight latest step
        drawText(PANEL_X, y, buf, GLUT_BITMAP_9_BY_15);
        y -= 18;
    }
    if ((int)px.size() > end) {
        glColor3f(0.4f, 0.4f, 0.4f);
        char buf[64];
        sprintf(buf, "... %d more steps (see terminal)",
                (int)px.size() - end);
        drawText(PANEL_X, y, buf, GLUT_BITMAP_9_BY_15);
    }
}

/*--------------------------------------------------------------------
 |  PRESET TEST CASES (R4: 8 cases testable without editing source)
 *-------------------------------------------------------------------*/
const char *caseName(int n)
{
    switch (n) {
        case 1: return "Case 1: line completely INSIDE the window";
        case 2: return "Case 2: line completely OUTSIDE (trivial reject)";
        case 3: return "Case 3: line crossing ONE boundary (right)";
        case 4: return "Case 4: line crossing TWO boundaries (left+top)";
        case 5: return "Case 5: HORIZONTAL line";
        case 6: return "Case 6: VERTICAL line";
        case 7: return "Case 7: STEEP positive-slope line (|m|>1)";
        case 8: return "Case 8: NEGATIVE-slope line";
        default: return "User-defined line";
    }
}

void loadPreset(int n)
{
    lines.clear();
    xminw = 18; yminw = 12; xmaxw = 55; ymaxw = 38;   // standard window
    Seg s;
    switch (n) {
        case 1: s = {25, 16, 48, 32}; break;  // fully inside
        case 2: s = { 3, 14, 10, 34}; break;  // fully outside (left)
        case 3: s = {35, 20, 70, 33}; break;  // crosses right boundary
        case 4: s = { 8, 18, 40, 44}; break;  // crosses left + top
        case 5: s = { 6, 25, 68, 25}; break;  // horizontal
        case 6: s = {30,  3, 30, 44}; break;  // vertical
        case 7: s = {24,  4, 36, 44}; break;  // steep positive (m=10/3)
        case 8: s = {10, 40, 62, 14}; break;  // negative slope (m=-1/2)
        default: return;
    }
    currentCase = n;
    lines.push_back(s);
    animStep = 0; playing = false;
    printf("\n================ %s ================\n", caseName(n));
}

/*--------------------------------------------------------------------
 |  TERMINAL LOG of generated pixels and clipping result (R2, R3)
 *-------------------------------------------------------------------*/
void logPixels(const Seg &s)
{
    vector<Pixel> px;
    midpointLine(s.x1, s.y1, s.x2, s.y2, px);
    printf("Midpoint raster of (%d,%d)-(%d,%d): %zu pixels\n",
           s.x1, s.y1, s.x2, s.y2, px.size());
    printf("  k   pixel(x,y)     d   pick\n");
    for (size_t i = 0; i < px.size(); i++)
        printf("%3zu   (%2d,%2d)    %4d   %s\n",
               i, px[i].x, px[i].y, px[i].d, pickName(px[i].pick));

    float a = s.x1, b = s.y1, c = s.x2, d = s.y2;
    int c1 = computeCode(a, b), c2 = computeCode(c, d);
    printf("Outcodes: P1 = %s   P2 = %s\n",
           codeToString(c1).c_str(), codeToString(c2).c_str());
    if (cohenSutherlandClip(a, b, c, d))
        printf("ACCEPTED -> clipped segment (%.2f,%.2f)-(%.2f,%.2f)\n",
               a, b, c, d);
    else
        printf("REJECTED -> no visible portion inside the window\n");
}

/*--------------------------------------------------------------------
 |  SCREENSHOT EXPORT  (creative feature, R5)
 *-------------------------------------------------------------------*/
void saveScreenshot()
{
    static int n = 1;
    int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT);
    vector<unsigned char> buf((size_t)w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, buf.data());
    char name[64];
    sprintf(name, "screenshot_%d.ppm", n++);   // convert ppm -> png later
    FILE *f = fopen(name, "wb");
    if (!f) { printf("Cannot write %s\n", name); return; }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int y = h - 1; y >= 0; y--)
        fwrite(&buf[(size_t)y * w * 3], 1, (size_t)w * 3, f);
    fclose(f);
    printf("Screenshot saved as %s\n", name);
}

/*--------------------------------------------------------------------
 |  DISPLAY
 *-------------------------------------------------------------------*/
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    if (showGrid) drawGrid();
    drawClipWindow();

    for (size_t li = 0; li < lines.size(); li++)
    {
        const Seg &s = lines[li];
        bool isLast  = (li == lines.size() - 1);

        /* 1. rasterize the ORIGINAL line with the midpoint algorithm */
        vector<Pixel> px;
        midpointLine(s.x1, s.y1, s.x2, s.y2, px);

        int shown = (int)px.size();
        if (animMode && isLast) shown = min(shown, animStep);

        glColor3f(0.35f, 0.55f, 0.95f);                  // blue pixels
        for (int i = 0; i < shown; i++) drawCell(px[i].x, px[i].y);

        /* 2. clip with Cohen-Sutherland ------------------------------ */
        float a = s.x1, b = s.y1, c = s.x2, d = s.y2;
        int code1 = computeCode(a, b), code2 = computeCode(c, d);
        bool accept = cohenSutherlandClip(a, b, c, d);

        /* 3. rasterize the CLIPPED segment (green, drawn on top) ----- */
        if (accept && (!animMode || !isLast || animStep >= (int)px.size()))
        {
            vector<Pixel> cpx;
            midpointLine((int)lround(a), (int)lround(b),
                         (int)lround(c), (int)lround(d), cpx);
            glColor3f(0.10f, 0.65f, 0.25f);
            for (size_t i = 0; i < cpx.size(); i++)
                drawCell(cpx[i].x, cpx[i].y);
        }

        /* 4. geometric reference line (reference display only, R2) -- */
        glColor3f(0.85f, 0.15f, 0.15f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
            glVertex2f(cx(s.x1), cy(s.y1));
            glVertex2f(cx(s.x2), cy(s.y2));
        glEnd();
        glLineWidth(1.0f);

        /* 5. outcode labels at the endpoints (R3) -------------------- */
        glColor3f(0.55f, 0.0f, 0.55f);
        float lx1 = min(cx(s.x1) + 8, (float)(OX + GRID_W * CELL - 95));
        float lx2 = min(cx(s.x2) + 8, (float)(OX + GRID_W * CELL - 95));
        drawText(lx1, min(cy(s.y1) + 8, (float)gridTop() - 16),
                 "P1 " + codeToString(code1), GLUT_BITMAP_HELVETICA_12);
        drawText(lx2, min(cy(s.y2) + 8, (float)gridTop() - 16),
                 "P2 " + codeToString(code2), GLUT_BITMAP_HELVETICA_12);

        /* 6. top-band status + animation text for the latest line --- */
        if (isLast)
        {
            char buf[200];
            glColor3f(0.10f, 0.10f, 0.10f);
            if (accept)
                sprintf(buf, "%s | P(%d,%d)-(%d,%d) | outcodes %s,%s | "
                        "ACCEPTED -> clipped (%.1f,%.1f)-(%.1f,%.1f)",
                        caseName(currentCase), s.x1, s.y1, s.x2, s.y2,
                        codeToString(code1).c_str(),
                        codeToString(code2).c_str(), a, b, c, d);
            else
                sprintf(buf, "%s | P(%d,%d)-(%d,%d) | outcodes %s,%s | "
                        "REJECTED (trivially outside, AND != 0000)",
                        caseName(currentCase), s.x1, s.y1, s.x2, s.y2,
                        codeToString(code1).c_str(),
                        codeToString(code2).c_str());
            drawText(OX, WIN_H - 56, buf, GLUT_BITMAP_HELVETICA_12);

            if (animMode) {
                glColor3f(0.0f, 0.3f, 0.7f);
                if (shown > 0) {
                    const Pixel &p = px[shown - 1];
                    sprintf(buf, "Animation step %d/%zu : tested d = %d "
                            "-> chose %s -> pixel(%d,%d)    "
                            "[SPACE = next step,  p = auto play]",
                            shown, px.size(), p.d, pickName(p.pick),
                            p.x, p.y);
                } else
                    sprintf(buf, "Animation armed: press SPACE for the "
                                 "first pixel, or p to auto-play.");
                drawText(OX, WIN_H - 80, buf, GLUT_BITMAP_HELVETICA_12);
            }

            /* 7. live step-log panel on the right ------------------- */
            drawStepPanel(px, shown);
        }
    }

    drawLegend();

    /* bottom help band: two separated lines, never overlapping ------ */
    if (showHelp) {
        glColor3f(0.25f, 0.25f, 0.32f);
        drawText(OX, 38,
            "L-click x2: new line   |   w + 2 clicks: clip window   |   "
            "l: line mode   |   i: type line   |   k: type window   |   "
            "1-8: preset test cases", GLUT_BITMAP_HELVETICA_12);
        drawText(OX, 14,
            "a: animation on/off   |   SPACE: step   |   p: play   |   "
            "s: screenshot   |   g: grid   |   c: clear   |   "
            "h: help   |   ESC: quit", GLUT_BITMAP_HELVETICA_12);
    }

    /* hover information (R5), bottom-right corner ------------------- */
    if (hoverX >= 0) {
        char buf[48];
        sprintf(buf, "hover pixel: (%d, %d)", hoverX, hoverY);
        glColor3f(0.05f, 0.45f, 0.10f);
        drawText(WIN_W - 230, 14, buf);
    }

    glutSwapBuffers();
}

/*--------------------------------------------------------------------
 |  INTERACTION
 *-------------------------------------------------------------------*/
void screenToCell(int mx, int my, int &gx, int &gy)
{
    int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT);
    float fx = mx * (float)WIN_W / w;            // window may be resized
    float fy = (h - my) * (float)WIN_H / h;
    gx = (int)floor((fx - OX) / CELL);
    gy = (int)floor((fy - OY) / CELL);
}

bool insideGrid(int gx, int gy)
{ return gx >= 0 && gy >= 0 && gx < GRID_W && gy < GRID_H; }

void mouse(int button, int state, int mx, int my)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    int gx, gy; screenToCell(mx, my, gx, gy);
    if (!insideGrid(gx, gy)) return;

    if (clickCount == 0) { tmpX = gx; tmpY = gy; clickCount = 1; }
    else {
        clickCount = 0;
        if (mode == MODE_LINE) {
            Seg s = {tmpX, tmpY, gx, gy};
            currentCase = 0;
            lines.push_back(s);
            animStep = 0; playing = false;
            logPixels(s);
        } else {                                   // MODE_WINDOW
            xminw = min(tmpX, gx); xmaxw = max(tmpX, gx);
            yminw = min(tmpY, gy); ymaxw = max(tmpY, gy);
            printf("Clip window set to [%.0f,%.0f]-[%.0f,%.0f]\n",
                   xminw, yminw, xmaxw, ymaxw);
            mode = MODE_LINE;
        }
    }
    glutPostRedisplay();
}

void passiveMotion(int mx, int my)
{
    int gx, gy; screenToCell(mx, my, gx, gy);
    if (insideGrid(gx, gy)) { hoverX = gx; hoverY = gy; }
    else                    { hoverX = hoverY = -1; }
    glutPostRedisplay();
}

void timer(int)
{
    if (playing) {
        animStep++;
        glutPostRedisplay();
        glutTimerFunc(120, timer, 0);
    }
}

void keyboard(unsigned char key, int, int)
{
    switch (key) {
        case 'l': mode = MODE_LINE;   clickCount = 0;
                  printf("Line mode: click two endpoints.\n");          break;
        case 'w': mode = MODE_WINDOW; clickCount = 0;
                  printf("Window mode: click two opposite corners.\n"); break;
        case 'i': {                                    // typed endpoints (R1)
            Seg s;
            printf("Enter x1 y1 x2 y2 (integers, 0..%d / 0..%d): ",
                   GRID_W - 1, GRID_H - 1);
            fflush(stdout);
            if (cin >> s.x1 >> s.y1 >> s.x2 >> s.y2) {
                currentCase = 0;
                lines.push_back(s);
                animStep = 0; playing = false;
                logPixels(s);
            }
            break;
        }
        case 'k': {                                    // typed window (R1)
            printf("Enter xmin ymin xmax ymax: ");
            fflush(stdout);
            float a, b, c, d;
            if (cin >> a >> b >> c >> d) {
                xminw = min(a, c); xmaxw = max(a, c);
                yminw = min(b, d); ymaxw = max(b, d);
            }
            break;
        }
        case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8':
            loadPreset(key - '0');
            if (!lines.empty()) logPixels(lines.back());
            break;
        case 'a': animMode = !animMode; animStep = 0; playing = false;
                  printf("Animation mode %s\n", animMode ? "ON" : "OFF");
                  break;
        case ' ': if (animMode) animStep++;                             break;
        case 'p': if (animMode && !playing) { playing = true;
                      glutTimerFunc(120, timer, 0); }                   break;
        case 's': saveScreenshot();                                     break;
        case 'g': showGrid = !showGrid;                                 break;
        case 'h': showHelp = !showHelp;                                 break;
        case 'c': lines.clear(); clickCount = 0; animStep = 0;
                  playing = false; currentCase = 0;
                  printf("Scene cleared.\n");                           break;
        case 27 : exit(0);
    }
    glutPostRedisplay();
}

/*--------------------------------------------------------------------
 |  SETUP
 *-------------------------------------------------------------------*/
void reshape(int w, int h)
{
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIN_W, 0, WIN_H);      // keep logical coordinate system
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char **argv)
{
    printf("====================================================\n");
    printf("  RASTER CLIP STUDIO  (CSE 4201 Assignment)\n");
    printf("  Midpoint Line Algorithm + Cohen-Sutherland Clip\n");
    printf("====================================================\n");
    printf("Press keys 1-8 in the graphics window for the preset\n");
    printf("test cases. Press h to toggle the on-screen help bar.\n\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(40, 30);
    glutCreateWindow("Raster Clip Studio - Midpoint Line + Cohen-Sutherland");

    glClearColor(0.985f, 0.985f, 0.99f, 1.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutPassiveMotionFunc(passiveMotion);
    glutKeyboardFunc(keyboard);

    loadPreset(1);                       // start with a visible example
    if (!lines.empty()) logPixels(lines.back());
    glutMainLoop();
    return 0;
}