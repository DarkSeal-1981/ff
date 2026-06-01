#include "Render.h"
#include "GUItextRectangle.h"
#include "MyShaders.h"
#include "ObjLoader.h"
#include "Texture.h"

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <cmath>
#include <vector>

#include "debout.h"

#include "MyOGL.h"
extern OpenGL gl;
#include "Light.h"
Light light;
#include "Camera.h"
Camera camera;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

bool texturing = true;
bool lightning = true;
bool alpha = false;

double tie_t = 0.0;
double tie_speed = 0.3;
bool tie_paused = false;

double tie2_t = 0.5;
double tie2_speed = 0.3;

void switchModes(OpenGL* sender, KeyEventArg arg)
{
    auto key = LOWORD(MapVirtualKeyA(arg.key, MAPVK_VK_TO_CHAR));
    switch (key)
    {
    case 'L': lightning = !lightning; break;
    case 'T': texturing = !texturing; break;
    case 'A': alpha = !alpha; break;
    }
}

void TieControl(OpenGL* sender, KeyEventArg arg)
{
    if (arg.key == VK_UP) {
        tie_speed += 0.2;
        tie2_speed = tie_speed;
        if (tie_speed > 2.0) tie_speed = 2.0;
    }
    else if (arg.key == VK_DOWN) {
        tie_speed -= 0.2;
        tie2_speed = tie_speed;
        if (tie_speed < 0) tie_speed = 0;
    }
    else if (arg.key == VK_SPACE) {
        tie_paused = !tie_paused;
    }
    else if (arg.key == 'R' || arg.key == 'r') {
        tie_t = 0.0;
        tie2_t = 0.5;
    }
}

template <typename T, int M1, int N1, int M2, int N2>
void MatrixMultiply(const T* a, const T* b, T* c)
{
    for (int i = 0; i < M1; ++i)
        for (int j = 0; j < N2; ++j) {
            c[i * N2 + j] = T(0);
            for (int k = 0; k < N1; ++k)
                c[i * N2 + j] += a[i * N1 + k] * b[k * N2 + j];
        }
}

GuiTextRectangle text;

Shader cassini_sh, phong_sh, vb_sh, simple_texture_sh;
Texture stankin_tex, vb_tex, monkey_tex;
Texture floorTex;   // пол (12788.png)
Texture wallTex;    // стены домов (879.png)
Texture roofTex;    // крыши домов (888.png)
Texture deathStarTex; // текстура Звезды Смерти (001.jpg)
ObjModel f;

void DrawSolidCube(double size)
{
    double s = size / 2.0;
    glBegin(GL_QUADS);
    glNormal3d(0, 0, 1); glVertex3d(-s, -s, s); glVertex3d(s, -s, s); glVertex3d(s, s, s); glVertex3d(-s, s, s);
    glNormal3d(0, 0, -1); glVertex3d(-s, -s, -s); glVertex3d(-s, s, -s); glVertex3d(s, s, -s); glVertex3d(s, -s, -s);
    glNormal3d(-1, 0, 0); glVertex3d(-s, -s, -s); glVertex3d(-s, -s, s); glVertex3d(-s, s, s); glVertex3d(-s, s, -s);
    glNormal3d(1, 0, 0); glVertex3d(s, -s, -s); glVertex3d(s, s, -s); glVertex3d(s, s, s); glVertex3d(s, -s, s);
    glNormal3d(0, -1, 0); glVertex3d(-s, -s, -s); glVertex3d(s, -s, -s); glVertex3d(s, -s, s); glVertex3d(-s, -s, s);
    glNormal3d(0, 1, 0); glVertex3d(-s, s, -s); glVertex3d(-s, s, s); glVertex3d(s, s, s); glVertex3d(s, s, -s);
    glEnd();
}

// --------------------------------------------------------------
// Куб с текстурами: стены (wallTex), крыша (roofTex), низ серый
// --------------------------------------------------------------
void DrawTexturedCubeWithWalls(double size)
{
    double s = size / 2.0;

    // Нижняя грань (не видна) – серый
    glDisable(GL_TEXTURE_2D);
    glColor3d(0.2, 0.2, 0.2);
    glBegin(GL_QUADS);
    glVertex3d(-s, -s, -s); glVertex3d(s, -s, -s);
    glVertex3d(s, s, -s); glVertex3d(-s, s, -s);
    glEnd();
    glEnable(GL_TEXTURE_2D);

    // Боковые грани (стены) – текстура wallTex
    if (texturing) {
        wallTex.Bind();
        glColor3d(1, 1, 1);
    }
    else {
        glColor3d(0.5, 0.5, 0.5);
    }
    glBegin(GL_QUADS);
    // передняя (Y = +s)
    glNormal3d(0, 1, 0);
    glTexCoord2d(0, 0); glVertex3d(-s, s, -s);
    glTexCoord2d(1, 0); glVertex3d(s, s, -s);
    glTexCoord2d(1, 1); glVertex3d(s, s, s);
    glTexCoord2d(0, 1); glVertex3d(-s, s, s);
    // задняя (Y = -s)
    glNormal3d(0, -1, 0);
    glTexCoord2d(0, 0); glVertex3d(-s, -s, -s);
    glTexCoord2d(1, 0); glVertex3d(s, -s, -s);
    glTexCoord2d(1, 1); glVertex3d(s, -s, s);
    glTexCoord2d(0, 1); glVertex3d(-s, -s, s);
    // левая (X = -s)
    glNormal3d(-1, 0, 0);
    glTexCoord2d(0, 0); glVertex3d(-s, -s, -s);
    glTexCoord2d(1, 0); glVertex3d(-s, s, -s);
    glTexCoord2d(1, 1); glVertex3d(-s, s, s);
    glTexCoord2d(0, 1); glVertex3d(-s, -s, s);
    // правая (X = +s)
    glNormal3d(1, 0, 0);
    glTexCoord2d(0, 0); glVertex3d(s, -s, -s);
    glTexCoord2d(1, 0); glVertex3d(s, s, -s);
    glTexCoord2d(1, 1); glVertex3d(s, s, s);
    glTexCoord2d(0, 1); glVertex3d(s, -s, s);
    glEnd();

    // Верхняя грань (крыша) – текстура roofTex
    if (texturing) {
        roofTex.Bind();
        glColor3d(1, 1, 1);
    }
    else {
        glColor3d(0.3, 0.3, 0.3);
    }
    glBegin(GL_QUADS);
    glNormal3d(0, 0, 1);
    glTexCoord2d(0, 0); glVertex3d(-s, -s, s);
    glTexCoord2d(1, 0); glVertex3d(s, -s, s);
    glTexCoord2d(1, 1); glVertex3d(s, s, s);
    glTexCoord2d(0, 1); glVertex3d(-s, s, s);
    glEnd();

    if (texturing) glBindTexture(GL_TEXTURE_2D, 0);
}

// --------------------------------------------------------------
void DrawTriangularPrism(double len, double width, double thick, double xShift, double zShift)
{
    double noseX = xShift;
    double backX = xShift - len;
    double leftY = -width / 2.0;
    double rightY = width / 2.0;
    double z_top = zShift + thick / 2.0;
    double z_bottom = zShift - thick / 2.0;

    glBegin(GL_TRIANGLES);
    glNormal3d(0, 0, 1);
    glVertex3d(noseX, 0, z_top);
    glVertex3d(backX, leftY, z_top);
    glVertex3d(backX, rightY, z_top);

    glNormal3d(0, 0, -1);
    glVertex3d(noseX, 0, z_bottom);
    glVertex3d(backX, rightY, z_bottom);
    glVertex3d(backX, leftY, z_bottom);

    glNormal3d(-sin(atan2(width / 2, len)), cos(atan2(width / 2, len)), 0);
    glVertex3d(noseX, 0, z_top);
    glVertex3d(backX, leftY, z_top);
    glVertex3d(backX, leftY, z_bottom);
    glVertex3d(noseX, 0, z_top);
    glVertex3d(backX, leftY, z_bottom);
    glVertex3d(noseX, 0, z_bottom);

    glNormal3d(sin(atan2(width / 2, len)), cos(atan2(width / 2, len)), 0);
    glVertex3d(noseX, 0, z_top);
    glVertex3d(noseX, 0, z_bottom);
    glVertex3d(backX, rightY, z_bottom);
    glVertex3d(noseX, 0, z_top);
    glVertex3d(backX, rightY, z_bottom);
    glVertex3d(backX, rightY, z_top);

    glNormal3d(-1, 0, 0);
    glVertex3d(backX, leftY, z_top);
    glVertex3d(backX, rightY, z_top);
    glVertex3d(backX, rightY, z_bottom);
    glVertex3d(backX, leftY, z_top);
    glVertex3d(backX, rightY, z_bottom);
    glVertex3d(backX, leftY, z_bottom);
    glEnd();
}

// --------------------------------------------------------------
void DrawStarDestroyer()
{
    double len1 = 2.0;
    double width1 = 1.2;
    double thick = 0.15;
    glColor3d(0.55, 0.55, 0.6);
    DrawTriangularPrism(len1, width1, thick, 0.0, 0.0);

    double len2 = len1 / 3.0;
    double width2 = width1 / 3.0;
    glColor3d(0.6, 0.6, 0.65);
    DrawTriangularPrism(len2, width2, thick, 0.0, 0.0);

    double len3 = 1.0;
    double width3 = 0.6;
    double thick3 = 0.12;
    double xShift3 = -0.95;
    double zShift3 = thick / 2.0 + thick3 / 2.0;
    glColor3d(0.65, 0.65, 0.7);
    DrawTriangularPrism(len3, width3, thick3, xShift3, zShift3);

    double len4 = 0.25;
    double width4 = 0.133;
    double thick4 = 0.16;
    double xShift4 = (xShift3 - len3) + 0.2;
    double zShift4 = zShift3 + thick3 / 2.0 + thick4 / 2.0;
    glColor3d(0.7, 0.7, 0.75);
    glPushMatrix();
    glTranslated(xShift4, 0.0, zShift4);
    glScaled(len4, width4, thick4);
    DrawSolidCube(1.0);
    glPopMatrix();

    double len5 = 0.3;
    double width5 = 0.5;
    double thick5 = 0.16;
    double xShift5 = xShift4;
    double zShift5 = zShift4 + thick4 / 2.0 + thick5 / 2.0;
    glColor3d(0.75, 0.75, 0.8);
    glPushMatrix();
    glTranslated(xShift5, 0.0, zShift5);
    glScaled(len5, width5, thick5);
    DrawSolidCube(1.0);
    glPopMatrix();

    glColor3d(0.3, 0.3, 0.4);
    glPushMatrix();
    glTranslated(-len1 + 0.2, -width1 / 3, -thick / 2 - 0.05);
    glScaled(0.3, 0.2, 0.1);
    DrawSolidCube(1.0);
    glPopMatrix();
    glPushMatrix();
    glTranslated(-len1 + 0.2, width1 / 3, -thick / 2 - 0.05);
    glScaled(0.3, 0.2, 0.1);
    DrawSolidCube(1.0);
    glPopMatrix();
}

// --------------------------------------------------------------
void DrawCity()
{
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 2.0f);
    double groundZ = -0.5;
    double epsilon = 0.001;

    // Сетка 5x5
    double xPos[5] = { -5.6, -2.8, 0.0, 2.8, 5.6 };
    double yPos[5] = { -5.6, -2.8, 0.0, 2.8, 5.6 };

    // Размеры (ширина, глубина, высота)
    double sizes[5][3] = {
        {0.7, 0.7, 0.6},
        {0.8, 0.8, 0.9},
        {1.0, 1.0, 1.2},
        {0.9, 0.9, 1.0},
        {1.1, 1.1, 1.4}
    };

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            int idx = (i + j) % 5;
            double w = sizes[idx][0];
            double d = sizes[idx][1];
            double h = sizes[idx][2];

            glPushMatrix();
            glTranslated(xPos[i], yPos[j], groundZ + h / 2.0 + epsilon);
            glScaled(w, d, h);
            DrawTexturedCubeWithWalls(1.0);
            glPopMatrix();
        }
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
}

// --------------------------------------------------------------
void DrawTieFighter()
{
    glPushMatrix();
    glScaled(0.15, 0.15, 0.15);
    // Корпус – чёрный
    glColor3d(0.1, 0.1, 0.1);
    glPushMatrix(); glScaled(0.5, 0.5, 0.5); DrawSolidCube(1.0); glPopMatrix();
    glColor3d(0.15, 0.15, 0.15);
    glPushMatrix(); glTranslated(-0.65, 0, 0); glScaled(0.8, 0.1, 0.1); DrawSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslated(0.65, 0, 0); glScaled(0.8, 0.1, 0.1); DrawSolidCube(1.0); glPopMatrix();
    glColor3d(0.12, 0.12, 0.12);
    glPushMatrix(); glTranslated(-1.0, 0, 0); glScaled(0.2, 1.2, 1.2); DrawSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslated(1.0, 0, 0); glScaled(0.2, 1.2, 1.2); DrawSolidCube(1.0); glPopMatrix();
    // Бластер – красный
    glColor3d(0.8, 0.2, 0.2);
    glPushMatrix(); glTranslated(0, 0, -0.45); glScaled(0.2, 0.2, 0.2); DrawSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

// --------------------------------------------------------------
void DrawDeathStar()
{
    glPushMatrix();
    glTranslated(0, 0, 6.0);

    double radius = 1.2;
    int stacks = 60;
    int slices = 60;

    if (texturing) {
        deathStarTex.Bind();
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    }
    else {
        glColor3d(0.3, 0.3, 0.35);
    }

    for (int i = 0; i < stacks; ++i) {
        double theta1 = i * M_PI / stacks;
        double theta2 = (i + 1) * M_PI / stacks;
        double z1 = radius * cos(theta1);
        double z2 = radius * cos(theta2);
        double r1 = radius * sin(theta1);
        double r2 = radius * sin(theta2);

        // Сдвигаем UV, чтобы полюса не сжимались в точку
        double tex_v1 = 0.05 + 0.9 * (double)i / stacks;
        double tex_v2 = 0.05 + 0.9 * (double)(i + 1) / stacks;

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j) {
            double phi = j * 2.0 * M_PI / slices;
            double x = cos(phi);
            double y = sin(phi);
            double tex_u = (double)j / slices;

            // верхняя точка
            if (texturing) glTexCoord2d(tex_u, tex_v1);
            glNormal3d(x * r1, y * r1, z1);
            glVertex3d(x * r1, y * r1, z1);
            // нижняя точка
            if (texturing) glTexCoord2d(tex_u, tex_v2);
            glNormal3d(x * r2, y * r2, z2);
            glVertex3d(x * r2, y * r2, z2);
        }
        glEnd();
    }

    if (texturing) glBindTexture(GL_TEXTURE_2D, 0);

    // Экваториальное кольцо
    glDisable(GL_LIGHTING);
    glColor3d(1.0, 1.0, 1.0);
    glLineWidth(2.0);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i <= 120; ++i) {
        double a = 2.0 * M_PI * i / 120.0;
        double x = radius * cos(a);
        double y = radius * sin(a);
        glVertex3d(x, y, 0.0);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glLineWidth(1.0);

    // Зелёный конус
    double dir_x = 0.70710678118;
    double dir_y = 0.0;
    double dir_z = 0.70710678118;
    double px = radius * dir_x;
    double py = radius * dir_y;
    double pz = radius * dir_z;
    double angle_rot = acos(dir_z) * 180.0 / M_PI;
    double axis_x = -dir_y;
    double axis_y = dir_x;
    double axis_z = 0.0;
    double len = sqrt(axis_x * axis_x + axis_y * axis_y);
    if (len > 0.0001) { axis_x /= len; axis_y /= len; }
    else { axis_x = 1.0; axis_y = 0.0; }
    glPushMatrix();
    glTranslated(px, py, pz);
    if (len > 0.0001) glRotated(angle_rot, axis_x, axis_y, axis_z);
    glRotated(180.0, 1.0, 0.0, 0.0);
    glColor3d(0.2, 0.9, 0.3);
    GLUquadric* cone = gluNewQuadric();
    gluQuadricNormals(cone, GLU_SMOOTH);
    gluCylinder(cone, 0.4, 0.0, 0.5, 24, 16);
    gluDeleteQuadric(cone);
    glPopMatrix();

    glPopMatrix();
}

// --------------------------------------------------------------
void initRender()
{
    cassini_sh.VshaderFileName = "shaders/v.vert";
    cassini_sh.FshaderFileName = "shaders/cassini.frag";
    cassini_sh.LoadShaderFromFile(); cassini_sh.Compile();

    phong_sh.VshaderFileName = "shaders/v.vert";
    phong_sh.FshaderFileName = "shaders/light.frag";
    phong_sh.LoadShaderFromFile(); phong_sh.Compile();

    vb_sh.VshaderFileName = "shaders/v.vert";
    vb_sh.FshaderFileName = "shaders/vb.frag";
    vb_sh.LoadShaderFromFile(); vb_sh.Compile();

    simple_texture_sh.VshaderFileName = "shaders/v.vert";
    simple_texture_sh.FshaderFileName = "shaders/textureShader.frag";
    simple_texture_sh.LoadShaderFromFile(); simple_texture_sh.Compile();

    // Загрузка текстур
    floorTex.LoadTexture("textures/12788.png");
    wallTex.LoadTexture("textures/879.png");
    roofTex.LoadTexture("textures/888.png");
    deathStarTex.LoadTexture("textures/001.jpg");

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    camera.caclulateCameraPos();
    gl.WheelEvent.reaction(&camera, &Camera::Zoom);
    gl.MouseMovieEvent.reaction(&camera, &Camera::MouseMovie);
    gl.MouseLeaveEvent.reaction(&camera, &Camera::MouseLeave);
    gl.MouseLdownEvent.reaction(&camera, &Camera::MouseStartDrag);
    gl.MouseLupEvent.reaction(&camera, &Camera::MouseStopDrag);
    camera.setPosition(5, 4, 15);

    gl.MouseMovieEvent.reaction(&light, &Light::MoveLight);
    gl.KeyDownEvent.reaction(&light, &Light::StartDrug);
    gl.KeyUpEvent.reaction(&light, &Light::StopDrug);
    light.SetPosition(0, 0, 15);

    gl.KeyDownEvent.reaction(switchModes);
    gl.KeyDownEvent.reaction(TieControl);

    text.setSize(512, 180);
}

float view_matrix[16];
double full_time = 0;
int location = 0;

void Render(double delta_time)
{
    full_time += delta_time;

    if (gl.isKeyPressed('F'))
        light.SetPosition(camera.x(), camera.y(), camera.z());

    camera.SetUpCamera();
    glGetFloatv(GL_MODELVIEW_MATRIX, view_matrix);
    light.SetUpLight();

    gl.DrawAxes();

    glBindTexture(GL_TEXTURE_2D, 0);
    glEnable(GL_NORMALIZE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    if (lightning) {
        glEnable(GL_LIGHTING);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    }
    if (texturing) {
        glEnable(GL_TEXTURE_2D);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    }
    if (alpha) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    float amb[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    float dif[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    float spec[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float sh = 0.2f * 256.0f;
    glMaterialfv(GL_FRONT, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, dif);
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT, GL_SHININESS, sh);
    glShadeModel(GL_SMOOTH);

    // ========= ПОЛ С ТЕКСТУРОЙ 12788.png =========
    if (texturing) {
        glActiveTexture(GL_TEXTURE0);
        floorTex.Bind();
    }
    glBegin(GL_QUADS);
    glNormal3d(0, 0, 1);
    if (texturing) {
        glTexCoord2d(0, 0); glVertex3d(-7, -7, -0.5);
        glTexCoord2d(1, 0); glVertex3d(7, -7, -0.5);
        glTexCoord2d(1, 1); glVertex3d(7, 7, -0.5);
        glTexCoord2d(0, 1); glVertex3d(-7, 7, -0.5);
    }
    else {
        glColor3d(0.5, 0.5, 0.5);
        glVertex3d(-7, -7, -0.5);
        glVertex3d(7, -7, -0.5);
        glVertex3d(7, 7, -0.5);
        glVertex3d(-7, 7, -0.5);
    }
    glEnd();
    if (texturing) glBindTexture(GL_TEXTURE_2D, 0);

    // Город
    DrawCity();

    // Три разрушителя
    glPushMatrix(); glTranslated(-3, -2, 3); glRotated(90, 0, 0, 1); DrawStarDestroyer(); glPopMatrix();
    glPushMatrix(); glTranslated(5, 3, 6); glRotated(-90, 0, 0, 1); DrawStarDestroyer(); glPopMatrix();
    glPushMatrix(); glTranslated(0, -3, 6); glRotated(0, 0, 0, 1); DrawStarDestroyer(); glPopMatrix();

    // Звезда Смерти
    DrawDeathStar();

    // Истребители
    if (!tie_paused) {
        tie_t += tie_speed * delta_time;
        tie2_t += tie2_speed * delta_time;
        if (tie_t > 1.0) tie_t -= 1.0;
        if (tie2_t > 1.0) tie2_t -= 1.0;
    }

    double orbit1_r = 4.5;
    double angle1 = tie_t * 2.0 * M_PI;
    double tx1 = orbit1_r * cos(angle1);
    double ty1 = orbit1_r * sin(angle1);
    double tz = 6.0;
    double next_angle1 = angle1 + 0.05;
    double nx1 = orbit1_r * cos(next_angle1);
    double ny1 = orbit1_r * sin(next_angle1);
    double tie_angle1 = atan2(ny1 - ty1, nx1 - tx1) * 180.0 / M_PI;
    glPushMatrix();
    glTranslated(tx1, ty1, tz);
    glRotated(tie_angle1, 0, 0, 1);
    glRotated(90, 0, 0, 1);
    DrawTieFighter();
    glPopMatrix();

    double orbit2_r = 5.0;
    double angle2 = tie2_t * 2.0 * M_PI;
    double tilt = 30.0 * M_PI / 180.0;
    double cos_tilt = cos(tilt);
    double sin_tilt = sin(tilt);
    double x2_plane = orbit2_r * cos(angle2);
    double y2_plane = orbit2_r * sin(angle2);
    double tx2 = x2_plane;
    double ty2 = y2_plane * cos_tilt;
    double tz2 = 6.0 + y2_plane * sin_tilt;
    double next_angle2 = angle2 + 0.05;
    double x2_plane_next = orbit2_r * cos(next_angle2);
    double y2_plane_next = orbit2_r * sin(next_angle2);
    double tx2_next = x2_plane_next;
    double ty2_next = y2_plane_next * cos_tilt;
    double dx = tx2_next - tx2;
    double dy = ty2_next - ty2;
    double tie_angle2 = atan2(dy, dx) * 180.0 / M_PI;
    glPushMatrix();
    glTranslated(tx2, ty2, tz2);
    glRotated(tie_angle2, 0, 0, 1);
    glRotated(90, 0, 0, 1);
    DrawTieFighter();
    glPopMatrix();

    // Орбиты (скрыты)
/*
glDisable(GL_LIGHTING);
glLineWidth(1.5);
glColor3d(0.6, 0.6, 0.6);
glBegin(GL_LINE_LOOP);
    for (int i = 0; i <= 100; ++i) {
        double a = 2.0 * M_PI * i / 100.0;
        double x = orbit1_r * cos(a);
        double y = orbit1_r * sin(a);
        glVertex3d(x, y, tz);
    }
glEnd();
glColor3d(0.8, 0.5, 0.2);
glBegin(GL_LINE_LOOP);
    for (int i = 0; i <= 100; ++i) {
        double a = 2.0 * M_PI * i / 100.0;
        double x = orbit2_r * cos(a);
        double y_plane = orbit2_r * sin(a);
        double y = y_plane * cos_tilt;
        double z = 6.0 + y_plane * sin_tilt;
        glVertex3d(x, y, z);
    }
glEnd();
glEnable(GL_LIGHTING);
glLineWidth(1.0);
*/

    // Текст интерфейса
    glActiveTexture(GL_TEXTURE0);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, gl.getWidth() - 1, 0, gl.getHeight() - 1, 0, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    std::wstringstream ss;
    ss << std::fixed << std::setprecision(3)
        << "T - " << (texturing ? L"[ON]OFF" : L"ON[OFF]") << L" textures\n"
        << "L - " << (lightning ? L"[ON]OFF" : L"ON[OFF]") << L" lighting\n"
        << "A - " << (alpha ? L"[ON]OFF" : L"ON[OFF]") << L" alpha\n"
        << "F - move light to camera\n"
        << "G / G+LMB - move light\n"
        << "UP/DOWN - TIE fighters speed\n"
        << "SPACE - pause\n"
        << "R - reset\n"
        << L"Light: (" << light.x() << "," << light.y() << "," << light.z() << ")\n"
        << L"Camera: (" << camera.x() << "," << camera.y() << "," << camera.z() << ")\n"
        << L"TIE1 (circle): t=" << tie_t << " speed=" << tie_speed
        << (tie_paused ? L" PAUSED" : L"") << '\n'
        << L"TIE2 (tilted 30°): t=" << tie2_t << '\n'
        << L"delta_time: " << delta_time << " full_time: " << full_time << std::endl;

    text.setPosition(10, gl.getHeight() - 10 - 180);
    text.setText(ss.str().c_str());
    text.Draw();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}