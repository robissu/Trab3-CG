#ifndef __VECTOR_3_H__
#define __VECTOR_3_H__

#include <math.h>
#include <stdio.h>

class Vector3
{
public:
    float x, y, z;

    // Construtor padrão
    Vector3()
    {
        x = y = z = 0.0f;
    }

    // Construtor parametrizado
    Vector3(float _x, float _y, float _z)
    {
        x = _x;
        y = _y;
        z = _z;
    }

    // Altera os valores do vetor de uma vez
    void set(float _x, float _y, float _z)
    {
        x = _x;
        y = _y;
        z = _z;
    }

    // Retorna o comprimento/módulo do vetor
    float magnitude()
    {
        return (float)sqrt(x * x + y * y + z * z);
    }

    // Normaliza o vetor (transforma em vetor unitário)
    void normalize()
    {
        float norm = (float)sqrt(x * x + y * y + z * z);

        if (norm == 0.0f)
        {
            printf("\n\nNormalize3D::Divisao por zero");
            x = 1.0f;
            y = 1.0f;
            z = 1.0f;
            return;
        }
        x /= norm;
        y /= norm;
        z /= norm;
    }

    // Sobrecarga do operador de Subtração (vetor - vetor)
    Vector3 operator - (const Vector3& v)
    {
        Vector3 aux(x - v.x, y - v.y, z - v.z);
        return aux;
    }

    // Sobrecarga do operador de Adição (vetor + vetor)
    Vector3 operator + (const Vector3& v)
    {
        Vector3 aux(x + v.x, y + v.y, z + v.z);
        return aux;
    }

    // Sobrecarga do operador de Multiplicação por Escalar (vetor * float)
    Vector3 operator * (float escalar)
    {
        Vector3 aux(x * escalar, y * escalar, z * escalar);
        return aux;
    }

    // Sobrecarga do operador de Divisão por Escalar (vetor / float)
    Vector3 operator / (float escalar)
    {
        if (escalar == 0.0f)
        {
            printf("\n\nDivisao por zero por escalar em Vector3");
            return Vector3(0.0f, 0.0f, 0.0f);
        }
        Vector3 aux(x / escalar, y / escalar, z / escalar);
        return aux;
    }
};

#endif