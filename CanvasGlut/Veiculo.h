#ifndef __VEICULO_H__
#define __VEICULO_H__

#include "Vector3.h"
#include "Terreno.h"
#include <math.h>

class Veiculo {
public:
    float x, z;
    float angulo;

    float distFrente  = 1.2f;
    float distTras    = 1.0f;
    float alturaCorpo = 1.0f; // elevacao dos vertices do topo em relacao as rodas

    Veiculo() {
        x = 0.0f;
        z = 0.0f;
        angulo = 0.0f;
    }

    // --- NOVA FUNÇÃO DE DETECÇÃO DE COLISÃO ---
    // Simula onde as rodas vão parar e verifica se saíram do limite de 17.9f
    bool validarPosicao(float nx, float nz, float angLocal) {
        float limite = 17.9f;

        // Calcula onde a roda da frente ficaria
        float w1x = nx + sinf(angLocal) * distFrente;
        float w1z = nz + cosf(angLocal) * distFrente;

        // Calcula onde as rodas de trás ficariam
        float angEsq = angLocal + 2.356f;
        float w2x = nx + sinf(angEsq) * distTras;
        float w2z = nz + cosf(angEsq) * distTras;

        float angDir = angLocal - 2.356f;
        float w3x = nx + sinf(angDir) * distTras;
        float w3z = nz + cosf(angDir) * distTras;

        // Se QUALQUER uma das rodas sair do limite, a posição é inválida (retorna falso)
        if (w1x < -limite || w1x > limite || w1z < -limite || w1z > limite) return false;
        if (w2x < -limite || w2x > limite || w2z < -limite || w2z > limite) return false;
        if (w3x < -limite || w3x > limite || w3z < -limite || w3z > limite) return false;

        return true; // Se todas estão dentro, o movimento é permitido
    }

    void mover(float dir) {
        // 1. Calcula qual seria a próxima posição (nx, nz)
        float nextX = x + sinf(angulo) * dir;
        float nextZ = z + cosf(angulo) * dir;

        // 2. Só aplica o movimento se a estrutura inteira couber no mapa
        if (validarPosicao(nextX, nextZ, angulo)) {
            x = nextX;
            z = nextZ;
        }
    }

    void virar(float dir) {
        // Tenta virar. Se a rotação jogar uma roda para fora do mapa, bloqueia o giro também.
        float nextAngulo = angulo + dir;
        if (validarPosicao(x, z, nextAngulo)) {
            angulo = nextAngulo;
        }
    }

    void obterRodas(Terreno& terreno, Vector3& p1, Vector3& p2, Vector3& p3) {
        float w1x = x + sinf(angulo) * distFrente;
        float w1z = z + cosf(angulo) * distFrente;

        float angEsq = angulo + 2.356f;
        float w2x = x + sinf(angEsq) * distTras;
        float w2z = z + cosf(angEsq) * distTras;

        float angDir = angulo - 2.356f;
        float w3x = x + sinf(angDir) * distTras;
        float w3z = z + cosf(angDir) * distTras;

        p1 = terreno.getPontoSuperficie(w1x, w1z);
        p2 = terreno.getPontoSuperficie(w2x, w2z);
        p3 = terreno.getPontoSuperficie(w3x, w3z);
    }

    // Retorna os 3 vertices do topo do corpo, elevados alturaCorpo acima das rodas.
    // Junto com obterRodas, os 6 vertices formam um prisma triangular.
    void obterTopo(Terreno& terreno, Vector3& t1, Vector3& t2, Vector3& t3) {
        obterRodas(terreno, t1, t2, t3);
        t1.y += alturaCorpo;
        t2.y += alturaCorpo;
        t3.y += alturaCorpo;
    }
};

#endif