#ifndef __TERRENO_H__
#define __TERRENO_H__

#include "Vector3.h"
#include <vector>
#include <stdlib.h>

// Estrutura simples para armazenar uma linha 3D do wireframe
struct Aresta3D {
    Vector3 p1, p2;
};

class Terreno {
public:
    Vector3 cp[10][10];          // Matriz 10x10 de pontos de controle
    std::vector<Aresta3D> malha; // Vetor que armazena todas as linhas a serem desenhadas

    Terreno() {
        gerar(false); // Inicia como "pouco ondulado"
    }

    // Função base polinomial de Bernstein para Bezier Cúbica
    float B(int i, float t) {
        float um_menos_t = 1.0f - t;
        if (i == 0) return um_menos_t * um_menos_t * um_menos_t;
        if (i == 1) return 3.0f * t * um_menos_t * um_menos_t;
        if (i == 2) return 3.0f * t * t * um_menos_t;
        if (i == 3) return t * t * t;
        return 0.0f;
    }

    // Calcula um ponto na superfície Bezier Bicúbica dado (u, v)
    Vector3 calcularBezierPatch(int startX, int startZ, float u, float v) {
        Vector3 p(0, 0, 0);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                float peso = B(i, u) * B(j, v);
                p = p + (cp[startX + i][startZ + j] * peso);
            }
        }
        return p;
    }

    // --- ADICIONE ESTA FUNÇÃO DENTRO DA CLASSE TERRENO ---
    // Retorna o Ponto 3D exato na superfície do terreno para uma coordenada X e Z
    Vector3 getPontoSuperficie(float x, float z) {
        float espacamento = 4.0f;
        float offset = 18.0f; // (9 * 4) / 2

        // Impede que o veículo caia para fora do mapa limitando as bordas
        float limite = 17.9f;
        if (x < -limite) x = -limite; if (x > limite) x = limite;
        if (z < -limite) z = -limite; if (z > limite) z = limite;

        // Converte do mundo [-18, 18] para o espaço paramétrico global [0.0, 3.0]
        float U = (x + offset) / 12.0f;
        float V = (z + offset) / 12.0f;

        // Descobre em qual patch o veículo está
        int px = (int)U;
        int pz = (int)V;

        // Frações locais do patch (de 0.0 a 1.0)
        float u = U - px;
        float v = V - pz;

        // Garante que não estoure o array da matriz
        if (px > 2) { px = 2; u = 1.0f; }
        if (pz > 2) { pz = 2; v = 1.0f; }

        return calcularBezierPatch(px * 3, pz * 3, u, v);
    }


    // Gera os pontos de controle e calcula as arestas do terreno
    void gerar(bool muitoOndulado) {
        float espacamento = 4.0f;
        float offset = (9 * espacamento) / 2.0f; // Para centralizar a matriz no ponto (0,0,0)

        // 1. Define os 10x10 pontos de controle com alturas aleatórias
        for (int i = 0; i < 10; i++) {
            for (int j = 0; j < 10; j++) {
                float px = i * espacamento - offset;
                float pz = j * espacamento - offset;
                float py = 0.0f;

                if (muitoOndulado) {
                    py = ((rand() % 200) / 10.0f) - 10.0f; // Altura entre -10 e 10
                }
                else {
                    py = ((rand() % 200) / 50.0f) - 2.0f;  // Altura entre -2 e 2
                }

                cp[i][j] = Vector3(px, py, pz);
            }
        }

        // 2. Calcula as arestas da malha
        malha.clear();
        int passos = 4; // 4x4 quadrados requerem 5 pontos (0, 0.25, 0.5, 0.75, 1.0)
        float step = 1.0f / passos;

        // Loop nos 3 patches em X e 3 patches em Z
        for (int px = 0; px < 3; px++) {
            for (int pz = 0; pz < 3; pz++) {
                int startX = px * 3; // Os patches compartilham bordas (0, 3, 6)
                int startZ = pz * 3;

                Vector3 pts[5][5];

                // Extrai os vértices do patch curvo
                for (int iu = 0; iu <= passos; iu++) {
                    for (int iv = 0; iv <= passos; iv++) {
                        float u = iu * step;
                        float v = iv * step;
                        pts[iu][iv] = calcularBezierPatch(startX, startZ, u, v);
                    }
                }

                // Cria as linhas conectando os vértices extraídos (wireframe)
                for (int iu = 0; iu <= passos; iu++) {
                    for (int iv = 0; iv <= passos; iv++) {
                        if (iu < passos) {
                            Aresta3D a = { pts[iu][iv], pts[iu + 1][iv] };
                            malha.push_back(a);
                        }
                        if (iv < passos) {
                            Aresta3D a = { pts[iu][iv], pts[iu][iv + 1] };
                            malha.push_back(a);
                        }
                    }
                }
            }
        }
    }
};

#endif