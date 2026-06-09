#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable:4996)

#include <GL/glut.h>
#include <GL/freeglut_ext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "gl_canvas2d.h"
#include "Vector3.h"
#include "Vector2.h"
#include "Terreno.h"
#include "Veiculo.h"
#include "Frames.h"

int screenWidth = 800, screenHeight = 600;

// Variáveis de controle de cena
Terreno terreno;
Veiculo triciclo;
bool muitoOndulado = false;
bool pontosControle = false;
// Instância para controle de taxa de quadros
Frames controleFrames;
float fpsAtual = 0.0f;

// Câmera e Mouse
float angX = 0.5f;
float angY = 0.0f;
float d = 400.0f;
int ultimoMouseX = 0;
int ultimoMouseY = 0;
bool mousedown = false;

// Estado do teclado para movimentação contínua
bool teclaFrente = false;
bool teclaTras = false;
bool teclaEsq = false;
bool teclaDir = false;

// --- Funções Matemáticas do Pipeline 3D ---
Vector3 escala(Vector3 p, float fator) {
    return p * fator;
}

Vector3 rotacionaY(Vector3 p, float angulo) {
    Vector3 aux;
    aux.x = p.x * cosf(angulo) + p.z * sinf(angulo);
    aux.y = p.y;
    aux.z = -p.x * sinf(angulo) + p.z * cosf(angulo);
    return aux;
}

Vector3 rotacionaX(Vector3 p, float angulo) {
    Vector3 aux;
    aux.x = p.x;
    aux.y = p.y * cosf(angulo) - p.z * sinf(angulo);
    aux.z = p.y * sinf(angulo) + p.z * cosf(angulo);
    return aux;
}

Vector3 transladaZ(Vector3 p, float z) {
    Vector3 aux = p;
    aux.z += z;
    return aux;
}

Vector2 projeta(Vector3 p, float d) {
    Vector2 aux;
    if (p.z <= 0.0f) p.z = 0.001f;
    aux.x = (p.x * d) / p.z;
    aux.y = (p.y * d) / p.z;
    return aux;
}

bool aplicarCamera(Vector3 p3D, Vector2& p2D_out) {
    p3D = escala(p3D, 8.0f);
    p3D = rotacionaX(p3D, angX);
    p3D = rotacionaY(p3D, angY);
    p3D = transladaZ(p3D, 250.0f);

    if (p3D.z < 1.0f) return false;

    p2D_out = projeta(p3D, d);
    return true;
}

// --- Renderização ---
void render() {
    // 1. CONTROLE DE FPS E CÁLCULO DO DELTA TIME
    fpsAtual = controleFrames.getFrames();

    // Se o FPS for muito baixo ou zero no frame inicial, define um delta padrão seguro
    float deltaTime = (fpsAtual > 1.0f) ? (1.0f / fpsAtual) : 0.016f;

    // Velocidades base por segundo reais no mundo virtual
    float velocidadeLinear = 8.0f;
    float velocidadeAngular = 3.0f;

    // Lógica de movimento multiplicada pelo Delta Time
    if (teclaFrente) triciclo.mover(velocidadeLinear * deltaTime);
    if (teclaTras)   triciclo.mover(-velocidadeLinear * deltaTime);
    if (teclaEsq)    triciclo.virar(velocidadeAngular * deltaTime);
    if (teclaDir)    triciclo.virar(-velocidadeAngular * deltaTime);

    CV::clear(1, 1, 1);
    CV::translate((float)screenWidth / 2.0f, (float)screenHeight / 2.0f);

    // 2. DESENHA A MALHA DO TERRENO (WIREFRAME)
    CV::color(0.6f, 0.6f, 0.6f);
    for (size_t i = 0; i < terreno.malha.size(); i++) {
        Vector2 out1, out2;
        if (aplicarCamera(terreno.malha[i].p1, out1) && aplicarCamera(terreno.malha[i].p2, out2)) {
            CV::line(out1.x, out1.y, out2.x, out2.y);
        }
    }

    // 3. DESENHA OS PONTOS DE CONTROLE (Bolinhas Vermelhas)
    if (pontosControle) {
        CV::color(2);
        for (int i = 0; i < 10; i++) {
            for (int j = 0; j < 10; j++) {
                Vector2 cp_2d;
                if (aplicarCamera(terreno.cp[i][j], cp_2d)) {
                    CV::circleFill(cp_2d.x, cp_2d.y, 2, 6);
                }
            }
        }
    }
    

    // 4. DESENHA O VEÍCULO (Triciclo)
    Vector3 w1, w2, w3;
    triciclo.obterRodas(terreno, w1, w2, w3);

    Vector2 rw1, rw2, rw3;
    if (aplicarCamera(w1, rw1) && aplicarCamera(w2, rw2) && aplicarCamera(w3, rw3)) {

        // Desenha o corpo do veículo
        CV::color(4); // Verde
        CV::line(rw1.x, rw1.y, rw2.x, rw2.y);
        CV::line(rw2.x, rw2.y, rw3.x, rw3.y);
        CV::line(rw3.x, rw3.y, rw1.x, rw1.y);

        // Desenha as 3 rodas
        CV::color(0); // Preto
        CV::circleFill(rw1.x, rw1.y, 5, 10);
        CV::circleFill(rw2.x, rw2.y, 5, 10);
        CV::circleFill(rw3.x, rw3.y, 5, 10);
    }

    // 5. INTERFACE TEXTUAL E DIAGNÓSTICO
    CV::translate(0, 0);
    CV::color(0, 0, 0);

    char textoFps[30];
    sprintf(textoFps, "FPS: %.2f", fpsAtual);
    CV::text(10, 20, textoFps);

    CV::text(10, 40, muitoOndulado ? "Terreno: Muito Ondulado [M para mudar]" : "Terreno: Pouco Ondulado [M para mudar]");
    CV::text(10, 60, "Setas do Teclado ou W/A/S/D: Dirigir o Veiculo");
    CV::text(10, 80, "Mouse: Clicar e arrastar para girar a camera");
}

// --- Controles ---
void keyboard(int key) {
    if (key == 27) exit(0);

    if (key == 'm' || key == 'M') {
        muitoOndulado = !muitoOndulado;
        terreno.gerar(muitoOndulado);
    }

    if (key == 'p' || key == 'P') {
        pontosControle = !pontosControle;
    }


    if (key == 201 || key == 'w' || key == 'W') teclaFrente = true;
    if (key == 203 || key == 's' || key == 'S') teclaTras = true;
    if (key == 200 || key == 'a' || key == 'A') teclaEsq = true;
    if (key == 202 || key == 'd' || key == 'D') teclaDir = true;
}

void keyboardUp(int key) {
    if (key == 201 || key == 'w' || key == 'W') teclaFrente = false;
    if (key == 203 || key == 's' || key == 'S') teclaTras = false;
    if (key == 200 || key == 'a' || key == 'A') teclaEsq = false;
    if (key == 202 || key == 'd' || key == 'D') teclaDir = false;
}

void mouse(int button, int state, int wheel, int direction, int x, int y) {
    if (state == 0) {
        mousedown = true;
        ultimoMouseX = x;
        ultimoMouseY = y;
    }
    else if (state == 1) {
        mousedown = false;
    }

    if (mousedown) {
        int deX = x - ultimoMouseX;
        int deY = y - ultimoMouseY;

        angY += deX * 0.005f;
        angX += deY * 0.005f;

        ultimoMouseX = x;
        ultimoMouseY = y;
    }
}

int main(void) {
    CV::init(&screenWidth, &screenHeight, "Simulador de Veiculo Terreno - Estabilizado");
    CV::run();
}