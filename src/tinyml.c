#include "headers/tinyml.h"

ambiente_t tinyml_predict(const tinyml_input_t *in)
{
    float t = in->temperatura;
    float u = in->umidade;
    float l = in->luminosidade;

    // NOITE FRIA SECA
    if (t <= 20.70f && u <= 61.50f && l <= 35.0f) {
        return NOITE_FRIA_SECA;
    }

    // NOITE FRIA UMIDA
    if (t <= 20.70f && u > 61.50f && l <= 35.0f) {
        return NOITE_FRIA_UMIDA;
    }

    // NOITE QUENTE
    if (t > 27.35f && l <= 35.0f) {
        return NOITE_QUENTE;
    }

    // DIA AMENO
    if (t > 20.70f && t <= 27.35f && l > 35.0f) {
        return DIA_AMENO;
    }

    // DIA QUENTE SECO
    if (t > 27.35f && u <= 61.50f && l > 35.0f) {
        return DIA_QUENTE_SECO;
    }

    // DIA QUENTE UMIDO
    if (t > 27.35f && u > 61.50f && l > 35.0f) {
        return DIA_QUENTE_UMIDO;
    }

    // Caso nenhum se encaixe, retorna padrão
    return NOITE_FRIA_SECA;
}

