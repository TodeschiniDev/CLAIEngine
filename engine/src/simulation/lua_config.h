/* Incluido a forca em todos os arquivos do Lua. */
/* Semente fixa do hash de textos: mesma ordem interna em toda execucao. */
#define luai_makeseed(L) 0u
/* Operador ^ com a matematica propria (a do sistema muda entre Windows e Linux). */
double clai_pow(double a, double b);
#define luai_numpow(L, a, b) ((void)L, clai_pow(a, b))
