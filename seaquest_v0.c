/**
 * @file seaquest_v0_documentado.c
 * @brief Versao inicial de um jogo inspirado em Seaquest, usando Allegro 5.
 *
 * Este arquivo é o trabalho pratico de PDS-1.
 * O codigo fornecido ja cria a janela, trata as teclas W, A, S e D,
 * desenha um submarino e um objeto circular e atualiza suas posicoes.

 * O projeto utiliza Allegro 5.0.10 e requer o arquivo de fonte
 * "arial.ttf" no diretorio de execucao para desenhar textos.
 *
 * Os comentarios descrevem o comportamento efetivamente implementado.
 */

#include <stdio.h>
#include <stdlib.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <math.h>
#include <time.h>

typedef struct Tiro {
	float x, y;
	int vel;	
	int dir_x;
	float dano;
	int ativo;
	ALLEGRO_COLOR color;
} Tiro;

typedef struct Sub {
	float x, y;
	int vel;	
	int dir_x;
	int dir_y;
	float oxygen;
	ALLEGRO_COLOR color;
} Sub;


typedef struct Diver {
	float x,y;
	int dir_x;
	int vel;
	int foe; // Indicador reservado para diferenciar mergulhadores e inimigos.
	int largura, altura; // largura e altura de acordo com tipo de diver (inimigo ou do bem)
	int vida;
	ALLEGRO_COLOR color;
} Diver;


/* Frequencia de atualizacao do jogo, em quadros por segundo.
 * As velocidades das estruturas sao medidas em pixels por quadro. */
const float FPS = 100;


const int SCREEN_W = 960;
const int SCREEN_H = 540;
const int SUB_HEIGHT = 20;
const int SUB_WIDTH = 80;
const int SUB_VEL_ABOVE = 5;
const int SUB_VEL_SEA = 1;


#define NUM_DIVERS 12
const int DIVER_WIDTH = 17;
const int DIVER_HEIGHT = 10;
const int MAX_OXYGEN = 12;

const int FOE_WIDTH = 22;
const int FOE_HEIGTH = 8;

const int TIRO_WIDTH = 4;
const int TIRO_HEIGHT = 4;

int SEA_LEVEL;
int SCORE = 0;


ALLEGRO_COLOR SEA_COLOR;
ALLEGRO_COLOR SKY_COLOR;
ALLEGRO_FONT *size_32;
float MAX_DIST_COLLISION_DIVER;
float MAX_DIST_COLLISION_FOE;

//RESETAR MERGULHADOR / INIMIGO QUANDO PASSAR DA BORDA DA TELA
void resetDiver(Diver *diver) {
	int distancia_tela;

	diver->foe = rand() % 2;
	if(diver->foe == 0) {
		diver->color = al_map_rgb(255, 255, 255);
		diver->largura = DIVER_WIDTH;
		diver->altura = DIVER_HEIGHT;
	}
	else if(diver->foe == 1) {
		diver->color = al_map_rgb(255, 0, 0);
		diver->largura = FOE_WIDTH;
		diver->altura = FOE_HEIGTH;
	}
		
	diver->dir_x = (rand() % 2) * 2 - 1; //RANDOMIZA ENTRE -1 e 1, ESQUEDA OU DIREITA
	distancia_tela = rand() % 1000; // RANDOMIZA DISTANCIA PARA OBJETOS NASCEREM (PARA TEREM DISTÂNCIAS DIFERENTES E TEMPOS NA TELA DIFERENTES)
	if(diver->dir_x == -1)
		diver->x = SCREEN_W + distancia_tela;
	else
		diver->x = -diver->largura - distancia_tela;

	diver->y = SEA_LEVEL + 20 + rand() % (SCREEN_H - diver->altura - SEA_LEVEL - 5);

	diver->vel = 1 + (rand() % 3);
	diver->vida = 1;
}

/*COLISÃO OCORRE QUANDO AS 4 CONDIÇÕES SÃO ATENDIDAS:
A borda direita do submarino passou da borda esquerda do diver/foe (sub.x + SUB_WIDTH >= d.x)
A borda esquerda do submarino está antes da borda direita do diver/foe (sub.x <= d.x + d.largura)
A borda inferior do submarino passou do topo do diver/foe (sub.y + SUB_HEIGHT >= d.y)
O topo do submarino está acima da borda inferior do diver/foe (sub.y <= d.y + d.altura)
*/

int verificarColisao(Sub sub, Diver diver) {
	if(sub.x + SUB_WIDTH >= diver.x && sub.x <= diver.x + diver.largura && sub.y + SUB_HEIGHT >= diver.y && sub.y <= diver.y + diver.altura)
		return 1;
	return 0;
}

int verificarColisaoTiro(Tiro tiro, Diver diver) {
	if(tiro.x + TIRO_WIDTH >= diver.x && tiro.x <= diver.x + diver.largura && tiro.y + TIRO_HEIGHT >= diver.y && tiro.y <= diver.y + diver.altura)
		return 1;
	return 0;
}

void initGlobalVars() {
	SEA_LEVEL = SCREEN_H/6;
	SEA_COLOR = al_map_rgb(0,0,155);
	SKY_COLOR = al_map_rgb(10,10,10);
	size_32 = al_load_font("arial.ttf", 32, 1);   
}

void drawScenario(Sub sub) {

   al_clear_to_color(SEA_COLOR);   
   
   al_draw_filled_rectangle(0, 0, SCREEN_W, SEA_LEVEL, al_map_rgb(70,70,70));

   al_draw_filled_rectangle(SCREEN_W - 30 - (sub.oxygen * 25), 20, SCREEN_W - 30, 50, al_map_rgb(173, 216, 230)); // BARRA DE OXIGÊNIO DIMINUINDO OU AUMENTANDO

   char text_score[4];
   sprintf(text_score, "%d", SCORE);
   al_draw_text(size_32, al_map_rgb(0, 200, 0), 10, 10, 0, text_score);   

}

void initSub(Sub *sub) {
	sub->x = 0;
	sub->y = SEA_LEVEL - SUB_HEIGHT/2;
	sub->vel = SUB_VEL_ABOVE;
	sub->dir_x = 0;
	sub->dir_y = 0;
	sub->oxygen = MAX_OXYGEN;
	sub->color = al_map_rgb(230, 230, 0);
}

void initTiro(Tiro *tiro, Sub *sub, float mouse_x) {
	tiro->ativo = 1;
	tiro->x = sub->x + SUB_WIDTH + 1;
	tiro->y = sub->y + SUB_HEIGHT / 2;
	tiro->vel = 9;
	if(mouse_x > sub->x + SUB_WIDTH)
		tiro->dir_x = 1;
	else
		tiro->dir_x = -1;
	tiro->dano = 1;
	tiro->color = sub->color;
}

void initDivers(Diver *divers) {
	for(int i = 0; i < NUM_DIVERS; i++) {
		resetDiver(&divers[i]);
	}
}

// --x esquerda ++direita --y cima ++y baixo SEA LEVEL - SUB_HEIGTH/2 é o TETO e o chão é o SCREEN_H


/**
 * @brief Imprime os atributos de um objeto para depuracao.
 * @param d Objeto cujos dados serao exibidos.
 * @param id Identificador exibido na mensagem.
 * @note Funcao auxiliar disponivel, mas nao chamada no laco principal.
 */
void printDiver(Diver d, int id) {
	printf("\n(%d) %.1f %.1f %d %d %d", id, d.x, d.y, d.dir_x, d.vel, d.foe);
}

void drawSub(Sub sub) {

	al_draw_filled_rounded_rectangle(sub.x, sub.y, sub.x+SUB_WIDTH, sub.y+SUB_HEIGHT, SUB_WIDTH/3, SUB_HEIGHT/3, sub.color);

}

void updateSub(Sub *s) {
	//DELIMITAÇÃO COLISÃO X
	if(s->dir_x > 0) {
		if(s->x + SUB_WIDTH + s->dir_x * s->vel <= SCREEN_W) 
			s->x += s->dir_x * s->vel;
	}
	else if(s->dir_x < 0) {
		if(s->x + SUB_WIDTH + s->dir_x * s->vel >= SUB_WIDTH) 
			s->x += s->dir_x * s->vel;
	}

	//DELIMITAÇÃO COLISÃO Y
	if(s->dir_y > 0) {
		if(s->y + SUB_HEIGHT + s->dir_y * s->vel <= SCREEN_H)
			s->y += s->dir_y * s->vel;
	}
	else if(s->dir_y < 0) {
		if(s->y + s->dir_y * s->vel >= SEA_LEVEL - SUB_HEIGHT/2)
			s->y += s->dir_y * s->vel;
	}

	//AUMENTAR OU DIMINUIR OXIGÊNIO E VELOCIDADE
	if(s->y > SEA_LEVEL - SUB_HEIGHT/2) {
		s->vel = SUB_VEL_SEA;
		if(s->oxygen >= 0)
			s->oxygen -= 0.01;
	}
	else if(s->y == SEA_LEVEL - SUB_HEIGHT/2) {
		s->vel = SUB_VEL_ABOVE;
		if(s->oxygen <= 12)
			s->oxygen += 0.05;
	}
}

void drawDiver(Diver diver) {
	if(diver.foe == 0)
		al_draw_filled_rounded_rectangle(diver.x, diver.y, diver.x+diver.largura, diver.y+diver.altura, diver.largura/3, diver.altura/3, diver.color);
	else if(diver.foe == 1)
		al_draw_filled_rectangle(diver.x, diver.y, diver.x+diver.largura, diver.y+diver.altura, diver.color);
}


void updateDiver(Diver *diver) {
	diver->x += diver->vel * diver->dir_x;

	if(diver->x >= SCREEN_W && diver->dir_x > 0)
		resetDiver(diver);
	else if(diver->x <= -diver->largura && diver->dir_x < 0)
		resetDiver(diver);
	if(diver->vida <= 0)
		resetDiver(diver);
}

void drawTiro(Tiro tiro) {
	al_draw_filled_rounded_rectangle(tiro.x, tiro.y, tiro.x+TIRO_WIDTH, tiro.y+TIRO_HEIGHT, TIRO_WIDTH/3, TIRO_HEIGHT/3, tiro.color);
}

void updateTiro(Tiro *tiro) {
	tiro->x += tiro->dir_x * tiro->vel;
	
	if(tiro->x >= SCREEN_W || tiro->x <= -TIRO_WIDTH)
		tiro->ativo = 0;
}
 
/**
 * @brief Inicializa a Allegro e executa o laco principal do jogo.
 *
 * Inicializa os modulos graficos, o temporizador, a janela, o teclado
 * e a fila de eventos. Cria um Sub e um Diver. A cada evento do timer,
 * desenha o cenario, atualiza as duas posicoes e apresenta o quadro.
 * As teclas W, A, S e D controlam a direcao; fechar a janela encerra
 * o laco. Ao terminar, apresenta uma tela com a pontuacao corrente.
 *
 * @param argc Quantidade de argumentos de linha de comando (nao usada).
 * @param argv Vetor de argumentos de linha de comando (nao usado).
 * @return 0 em caso de encerramento normal, ou -1 em determinadas
 *         falhas de inicializacao.
 */
int main(int argc, char **argv){

	// para usar rand() e randomizar
	srand(time(NULL));
	
	ALLEGRO_DISPLAY *display = NULL;
	ALLEGRO_EVENT_QUEUE *event_queue = NULL;
	ALLEGRO_TIMER *timer = NULL;
   
	// ----------------------- Rotinas de inicializacao -----------------------
    
	// Inicializa a biblioteca Allegro.
	if(!al_init()) {
		fprintf(stderr, "failed to initialize allegro!\n");
		return -1;
	}
	
    // Inicializa o modulo de primitivas graficas da Allegro.
    if(!al_init_primitives_addon()){
		fprintf(stderr, "failed to initialize primitives!\n");
        return -1;
    }	
	
	// Inicializa o modulo de carregamento de imagens (ainda nao utilizado).
	if(!al_init_image_addon()){
		fprintf(stderr, "failed to initialize image module!\n");
		return -1;
	}
   
	// Cria um temporizador que gera eventos a cada 1.0/FPS segundos.
    timer = al_create_timer(1.0 / FPS);
    if(!timer) {
		fprintf(stderr, "failed to create timer!\n");
		return -1;
	}
 
	// Cria uma janela de SCREEN_W por SCREEN_H pixels.
	display = al_create_display(SCREEN_W, SCREEN_H);
	if(!display) {
		fprintf(stderr, "failed to create display!\n");
		al_destroy_timer(timer);
		return -1;
	}

	// Habilita a entrada por teclado.
	if(!al_install_keyboard()) {
		fprintf(stderr, "failed to install keyboard!\n");
		return -1;
	}
	

	// Inicializa o modulo de fontes da Allegro.
	al_init_font_addon();

	// Inicializa o modulo que permite carregar fontes TrueType (TTF).
	if(!al_init_ttf_addon()) {
		fprintf(stderr, "failed to load tff font module!\n");
		return -1;
	}
	
	// Carrega novamente uma fonte local de tamanho 32 para uso na tela final.
    ALLEGRO_FONT *size_32 = al_load_font("arial.ttf", 32, 1);   
	if(size_32 == NULL) {
		fprintf(stderr, "font file does not exist or cannot be accessed!\n");
	}

 	// Cria a fila de eventos utilizada pelo laco principal.
	event_queue = al_create_event_queue();
	if(!event_queue) {
		fprintf(stderr, "failed to create event_queue!\n");
		al_destroy_display(display);
		return -1;
	}
   
	//habilita a entrada pelo mouse
	if(!al_install_mouse()) {
		fprintf(stderr, "falhou em instalar mouse!\n");
		return -1;
	}

	// Registra eventos da janela (por exemplo, o clique no botao de fechar).
	al_register_event_source(event_queue, al_get_display_event_source(display));
	// Registra os eventos produzidos pelo temporizador.
	al_register_event_source(event_queue, al_get_timer_event_source(timer));
	// Registra eventos de pressionamento e liberacao de teclas.
	al_register_event_source(event_queue, al_get_keyboard_event_source());

	// Registra eventos de mouse
	al_register_event_source(event_queue, al_get_mouse_event_source());

	initGlobalVars();


	Sub sub;
	initSub(&sub);

	Tiro tiro;
	tiro.ativo = 0;

	// inicia objetos do mars
	Diver *divers = calloc(NUM_DIVERS, sizeof(Diver));
	if(divers != NULL)
		initDivers(divers);
	else {
		printf("Erro ao tentar alocar memória para os divers\n");
		return -1;
	}

	// Inicia a emissao de eventos periodicos pelo temporizador.
	al_start_timer(timer);
	
	int playing = 1;
	while(playing) {
		ALLEGRO_EVENT ev;
		// Aguarda o proximo evento e armazena seus dados em ev.
		al_wait_for_event(event_queue, &ev);

		// A cada evento do temporizador, atualiza e desenha um quadro.
		if(ev.type == ALLEGRO_EVENT_TIMER) {

			drawScenario(sub);


			updateSub(&sub);

			if(sub.oxygen <= 0) // CASO OXIGÊNIO FIQUE ABAIXO DE 0, DÁ FIM DE JOGO
				playing = 0;

			drawSub(sub);

			if(tiro.ativo) {
				updateTiro(&tiro);
				drawTiro(tiro);
			}

			for(int i = 0; i < NUM_DIVERS; i++) {
				updateDiver(&divers[i]);
				drawDiver(divers[i]);

				if(verificarColisao(sub, divers[i])) {
					if(divers[i].foe == 0) {
						SCORE++;
						resetDiver(&divers[i]);
					}
					else if(divers[i].foe == 1)
						playing = 0;
				}

				if(verificarColisaoTiro(tiro, divers[i]) && tiro.ativo) {
					if(divers[i].foe == 1) {
						divers[i].vida -= tiro.dano;
						tiro.ativo = 0;
					}
						
				}
			}

			// Apresenta na janela o quadro que acabou de ser desenhado.
			al_flip_display();
		}
		// Fecha a partida caso a janela seja encerrada.
		else if(ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
			playing = 0;
		}

		// Ao pressionar uma tecla, altera a direcao de movimento.
		else if(ev.type == ALLEGRO_EVENT_KEY_DOWN) {

			switch(ev.keyboard.keycode) {
			// Tecla W: movimento para cima (no evento de pressionamento).
				case ALLEGRO_KEY_W:
					sub.dir_y--;
				break;

				case ALLEGRO_KEY_S:
					sub.dir_y++;
				break;

				case ALLEGRO_KEY_A:
					sub.dir_x--;
				break;

				case ALLEGRO_KEY_D:
					sub.dir_x++;
				break;	
			}
		}
		
		else if(ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
			if(ev.mouse.button == 1 && tiro.ativo == 0)
				initTiro(&tiro, &sub, ev.mouse.x);
		}
			

		else if(ev.type == ALLEGRO_EVENT_KEY_UP) {
			// Linha auxiliar de depuracao (desabilitada).
			//printf("\ncodigo tecla: %d", ev.keyboard.keycode);

			switch(ev.keyboard.keycode) {
			// Tecla W: interrompe a contribuicao da tecla para o movimento.
				case ALLEGRO_KEY_W:
					sub.dir_y++;
				break;

				case ALLEGRO_KEY_S:
					sub.dir_y--;
				break;

				case ALLEGRO_KEY_A:
					sub.dir_x++;
				break;

				case ALLEGRO_KEY_D:
					sub.dir_x--;
				break;	
				
			}
		}			

	} // Fim do laco principal.
     
	// Aguarda brevemente, exibe a pontuacao e libera recursos.
	
	al_rest(2);

	// Limpa a tela com uma cor clara para o resultado final.
	al_clear_to_color(al_map_rgb(230,240,250));
	
	//LÊ e CRIA ARQUIVO DE RECORD
	char my_text[40];	
	int record = 0;
	FILE *arq = fopen("record.txt", "r");
	
	if(arq != NULL) {
		fscanf(arq, "%d", &record);
		fclose(arq);
	}

	if(SCORE > record) {
		arq = fopen("record.txt", "w");
		fprintf(arq, "%d", SCORE);
		sprintf(my_text, "Score: %d Record: %d       NEW RECORD!", SCORE, SCORE);
		fclose(arq);
	} else {
		sprintf(my_text, "Score: %d\n Record: %d", SCORE, record);
	}
	al_draw_text(size_32, al_map_rgb(200, 0, 30), SCREEN_W/3, SCREEN_H/2, 0, my_text);


	
	// Apresenta a tela final na janela.
	al_flip_display();	
    al_rest(4);	
	
 
	al_destroy_timer(timer);
	al_destroy_display(display);
	al_destroy_event_queue(event_queue);
   
	//libera divers
	free(divers);
 
	return 0;
}