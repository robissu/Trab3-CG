// Trabalho 3 CG - Robson Daniel Marchesan //
/*
Foram usadas curvas de bezier para gerar o terreno
Clique e arraste com o mouse para rotacionar a camera
Clique P no teclado para mostrar ou ocultar os pontos de controle
Clique M para alternar entre mais ou menos ondulado
O veiculo possui um polígono triangular como corpo e 3 rodas
Para ocultar as faces eu usei o algoritmo do pintor onde eu faço uma media com a distancia Z dos 4 vertices de cada face e ordeno em um vetor
os que estão mais a frente um dos outros baseado na posição e orientação atual da simulação em relação a acmera
Para desenhar as faces eu fiz uma sobrecarga da funcao rectFill do canvas, passando os 4 vertices e pintando de branco, depois pintando as arestas de
forma que ocultem as que estão atrás
*/

#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable:4996)

#include <GL/glut.h>
#include <GL/freeglut_ext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>

#include "gl_canvas2d.h"
#include "Vector3.h"
#include "Vector2.h"
#include "Terreno.h"
#include "Veiculo.h"
#include "Frames.h"


int screenWidth = 800, screenHeight = 600;

// Quad ja projetado em 2D, com profundidade para ordenacao
struct QuadProjetado {
    Vector2 p[4];
    float profundidade;
};

Terreno terreno;
Veiculo triciclo;
bool muitoOndulado = false;
bool pontosControle = false;

Frames controleFrames;
float fpsAtual = 0.0f;

// Angulos da camera controlados pelo mouse
float angX = -0.5f;
float angY = 0.0f;
float d = 400.0f;

int ultimoMouseX = 0;
int ultimoMouseY = 0;
bool mousedown = false;

// Flags de teclas pressionadas para movimento continuo
bool teclaFrente = false;
bool teclaTras   = false;
bool teclaEsq    = false;
bool teclaDir    = false;

Vector3 escala(Vector3 p, float fator) {
    return p * fator;
}

Vector3 rotacionaY(Vector3 p, float angulo) {
    Vector3 aux;
    aux.x =  p.x * cosf(angulo) + p.z * sinf(angulo);
    aux.y =  p.y;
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

// Projecao perspectiva: divide X e Y pelo Z para simular profundidade
Vector2 projeta(Vector3 p, float d) {
    Vector2 aux;
    if (p.z <= 0.0f) p.z = 0.001f;
    aux.x = (p.x * d) / p.z;
    aux.y = (p.y * d) / p.z;
    return aux;
}

// Aplica todas as transformacoes da camera e retorna o ponto no espaco 3D da camera.
// O eixo Z resultante representa a distancia ate a camera (usado para ordenacao por profundidade).
Vector3 transformarCamera(Vector3 p3D) {
    p3D = escala(p3D, 8.0f);
    p3D = rotacionaX(p3D, angX);
    p3D = rotacionaY(p3D, angY);
    p3D = transladaZ(p3D, 250.0f);
    return p3D;
}

// Converte um ponto ja transformado para 2D via projecao perspectiva.
// Retorna false se o ponto estiver atras da camera (Z < 1).
bool projetar(Vector3 p3D, Vector2& p2D_out) {
    if (p3D.z < 1.0f) return false;
    p2D_out = projeta(p3D, d);
    return true;
}

// Atalho: transforma e projeta em uma unica chamada.
bool aplicarCamera(Vector3 p3D, Vector2& p2D_out) {
    return projetar(transformarCamera(p3D), p2D_out);
}

// Atualiza a posicao do veiculo com base nas teclas pressionadas,
// usando delta time para que a velocidade seja independente do FPS.
void atualizarVeiculo(float deltaTime) {
    float velocidadeLinear  = 8.0f;
    float velocidadeAngular = 3.0f;

    if (teclaFrente) triciclo.mover( velocidadeLinear  * deltaTime);
    if (teclaTras)   triciclo.mover(-velocidadeLinear  * deltaTime);
    if (teclaEsq)    triciclo.virar(-velocidadeAngular * deltaTime);
    if (teclaDir)    triciclo.virar( velocidadeAngular * deltaTime);
}


// Ordena o vetor de quads do mais longe para o mais perto usando bubble sort.
// Compara a profundidade (Z medio) de cada par adjacente e troca se estiver fora de ordem.
void ordenarZ(std::vector<QuadProjetado>& lista) {
    int n = (int)lista.size();
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (lista[j].profundidade < lista[j + 1].profundidade) {
                QuadProjetado temp = lista[j];
                lista[j] = lista[j + 1];
                lista[j + 1] = temp;
            }
        }
    }
}

// Projeta todos os quads do terreno, descarta os que estao atras da camera
// e ordena os visiveis do mais longe para o mais perto (algoritmo pintor).
std::vector<QuadProjetado> construirListaOrdenada() {
    std::vector<QuadProjetado> lista;

    for (size_t i = 0; i < terreno.quads.size(); i++) {
        QuadProjetado qp;
        bool visivel = true;
        qp.profundidade = 0.0f;

        for (int k = 0; k < 4; k++) {
            Vector3 tc = transformarCamera(terreno.quads[i].p[k]);
            qp.profundidade += tc.z;
            if (!projetar(tc, qp.p[k])) { visivel = false; break; }
        }

        if (visivel) {
            qp.profundidade /= 4.0f; // profundidade media do quad
            lista.push_back(qp);
        }
    }

    // Ordena do maior Z (mais longe) para o menor Z (mais perto)
    ordenarZ(lista);

    return lista;
}

// Desenha um unico quad: primeiro preenche de branco para apagar
// o que foi desenhado atras, depois desenha as arestas do wireframe.
void desenharQuad(QuadProjetado& qp) {
    // Preenchimento branco remove linhas de quads mais distantes
    CV::color(1, 1, 1);
    CV::rectFill(qp.p[0], qp.p[1], qp.p[2], qp.p[3]);

    // Arestas do wireframe
    CV::color(0.6f, 0.6f, 0.6f);
    CV::line(qp.p[0].x, qp.p[0].y, qp.p[1].x, qp.p[1].y);
    CV::line(qp.p[1].x, qp.p[1].y, qp.p[2].x, qp.p[2].y);
    CV::line(qp.p[2].x, qp.p[2].y, qp.p[3].x, qp.p[3].y);
    CV::line(qp.p[3].x, qp.p[3].y, qp.p[0].x, qp.p[0].y);
}

// Desenha o terreno completo com remocao de faces ocultas.
void desenharTerreno() {
    std::vector<QuadProjetado> quadsVisiveis = construirListaOrdenada();
    for (int i = 0; i < (int)quadsVisiveis.size(); i++)
        desenharQuad(quadsVisiveis[i]);
}

// Desenha os pontos de controle da superficie Bezier (ativado com P).
void desenharPontosControle() {
    CV::color(2); // vermelho
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            Vector2 cp_2d;
            if (aplicarCamera(terreno.cp[i][j], cp_2d))
                CV::circleFill(cp_2d.x, cp_2d.y, 2, 6);
        }
    }
}

// Desenha o triciclo como um prisma triangular:
// - Face inferior (base): triangulo no chao onde ficam as rodas
// - Face superior (topo): triangulo elevado por alturaCorpo
// - 3 faces laterais: retangulos conectando base e topo
// - 3 circulos pretos nas rodas
void desenharVeiculo() {
    Vector3 w1, w2, w3;
    triciclo.obterRodas(terreno, w1, w2, w3);

    Vector3 t1, t2, t3;
    triciclo.obterTopo(terreno, t1, t2, t3);

    // Projeta os 6 vertices do prisma
    Vector2 rw1, rw2, rw3, rt1, rt2, rt3;
    if (!aplicarCamera(w1, rw1) || !aplicarCamera(w2, rw2) || !aplicarCamera(w3, rw3))
        return;
    if (!aplicarCamera(t1, rt1) || !aplicarCamera(t2, rt2) || !aplicarCamera(t3, rt3))
        return;

    CV::color(3); // verde

    // Face inferior
    float vxb[3] = { rw1.x, rw2.x, rw3.x };
    float vyb[3] = { rw1.y, rw2.y, rw3.y };
    CV::triangleFill(vxb, vyb);

    // Face superior
    float vxt[3] = { rt1.x, rt2.x, rt3.x };
    float vyt[3] = { rt1.y, rt2.y, rt3.y };
    CV::triangleFill(vxt, vyt);

    // 3 faces laterais
    CV::rectFill(rw1, rw2, rt2, rt1);
    CV::rectFill(rw2, rw3, rt3, rt2);
    CV::rectFill(rw3, rw1, rt1, rt3);

    // Arestas do prisma
    CV::color(0); // preto
    CV::line(rw1.x, rw1.y, rw2.x, rw2.y); // base
    CV::line(rw2.x, rw2.y, rw3.x, rw3.y);
    CV::line(rw3.x, rw3.y, rw1.x, rw1.y);
    CV::line(rt1.x, rt1.y, rt2.x, rt2.y); // topo
    CV::line(rt2.x, rt2.y, rt3.x, rt3.y);
    CV::line(rt3.x, rt3.y, rt1.x, rt1.y);
    CV::line(rw1.x, rw1.y, rt1.x, rt1.y); // pilares verticais
    CV::line(rw2.x, rw2.y, rt2.x, rt2.y);
    CV::line(rw3.x, rw3.y, rt3.x, rt3.y);

    // Rodas
    CV::circleFill(rw1.x, rw1.y, 5, 10);
    CV::circleFill(rw2.x, rw2.y, 5, 10);
    CV::circleFill(rw3.x, rw3.y, 5, 10);
}

// Desenha o HUD com FPS e instrucoes de controle.
void desenharInterface() {
    CV::translate(0, 0);
    CV::color(0, 0, 0);

    char textoFps[30];
    sprintf(textoFps, "FPS: %.2f", fpsAtual);
    CV::text(10, 20, textoFps);

    CV::text(10, 40, muitoOndulado ? "Terreno: Muito Ondulado [M para mudar]" : "Terreno: Pouco Ondulado [M para mudar]");
    CV::text(10, 60, pontosControle ? "Pontos de Controle: Visiveis [P para ocultar]" : "Pontos de Controle: Ocultos [P para mostrar]");
    CV::text(10, 80, "W/A/S/D ou Setas: Mover o veiculo");
    CV::text(10, 100, "Mouse: Arrastar para girar a camera");
}


void render() {
    fpsAtual = controleFrames.getFrames();
    float deltaTime = (fpsAtual > 1.0f) ? (1.0f / fpsAtual) : 0.016f;

    atualizarVeiculo(deltaTime);

    CV::clear(1, 1, 1);
    CV::translate((float)screenWidth / 2.0f, (float)screenHeight / 2.0f);

    desenharTerreno();

    if (pontosControle)
        desenharPontosControle();

    desenharVeiculo();

    desenharInterface();
}

void keyboard(int key) {
    if (key == 27) exit(0);

    // M: alterna entre terreno suave e muito ondulado
    if (key == 'm' || key == 'M') {
        muitoOndulado = !muitoOndulado;
        terreno.gerar(muitoOndulado);
    }

    // P: mostra/oculta os pontos de controle da superficie Bezier
    if (key == 'p' || key == 'P')
        pontosControle = !pontosControle;

    // Movimento continuo: ativa flag enquanto a tecla esta pressionada
    if (key == 201 || key == 'w' || key == 'W') teclaFrente = true;
    if (key == 203 || key == 's' || key == 'S') teclaTras   = true;
    if (key == 200 || key == 'a' || key == 'A') teclaEsq    = true;
    if (key == 202 || key == 'd' || key == 'D') teclaDir    = true;
}

// Desativa a flag de movimento quando a tecla e solta.
void keyboardUp(int key) {
    if (key == 201 || key == 'w' || key == 'W') teclaFrente = false;
    if (key == 203 || key == 's' || key == 'S') teclaTras   = false;
    if (key == 200 || key == 'a' || key == 'A') teclaEsq    = false;
    if (key == 202 || key == 'd' || key == 'D') teclaDir    = false;
}

// Rotaciona a camera pelo delta do mouse enquanto o botao esta pressionado.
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
        angY += (x - ultimoMouseX) * 0.005f;
        angX += (y - ultimoMouseY) * 0.005f;
        ultimoMouseX = x;
        ultimoMouseY = y;
    }
}


int main(void) {
    CV::init(&screenWidth, &screenHeight, "T3 - Robson Daniel Marchesan");
    CV::run();
}
