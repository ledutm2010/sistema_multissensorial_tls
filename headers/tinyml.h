#ifndef TINYML_H
#define TINYML_H

typedef enum {
    DIA_QUENTE_SECO  = 0,
    DIA_QUENTE_UMIDO = 1,
    DIA_AMENO        = 2,
    NOITE_FRIA_SECA  = 3,
    NOITE_FRIA_UMIDA = 4,
    NOITE_QUENTE     = 5
} ambiente_t;

typedef struct {
    float temperatura;
    float umidade;
    float luminosidade;
} tinyml_input_t;

ambiente_t tinyml_predict(const tinyml_input_t *in);

#endif
