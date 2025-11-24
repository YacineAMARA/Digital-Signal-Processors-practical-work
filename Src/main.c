#include "main.h"
#include "mx_init.h"
#include "filter_Coeff.h"
#include "musique.h"

#define AUDIOFREQ_16K 		((uint32_t)16000U)  //AUDIOFREQ_16K = 16 Khz
#define BUFFER_SIZE_INPUT	4000
#define BUFFER_SIZE_OUTPUT	4000
#define BUFFER_SIZE_SINUS 	16000
#define BUFFER_SIZE_AUDIO	16000
#define AMPLITUDE			300
#define SAI_WAIT			100
#define TIME_START			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET)
#define TIME_STOP			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET)
#define PI					3.141592


extern SAI_HandleTypeDef hsai_BlockA2;
extern SAI_HandleTypeDef hsai_BlockB2;
extern TIM_HandleTypeDef htim3;

int16_t sinusTable[BUFFER_SIZE_SINUS]  = { 0 };
int16_t audioTable[BUFFER_SIZE_SINUS]  = { 0 };
int16_t bufferInputRight[BUFFER_SIZE_INPUT] = { 0 };
int16_t bufferInputLeft[BUFFER_SIZE_INPUT]  = { 0 };
int16_t bufferOutputRight[BUFFER_SIZE_OUTPUT] = { 0 };
int16_t bufferOutputLeft[BUFFER_SIZE_OUTPUT] = { 0 };
int16_t echInputLeft   = 0;
int16_t echInputRight  = 0;
int16_t echOutputRight = 0;
int16_t echOutputLeft  = 0;

uint32_t INDEX = BUFFER_SIZE_INPUT-1 ;

void passThrough(void);
void passThrough(void){

	/* Reception des échantillons d'entrée */
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right

	/*  Output = Input */
	echOutputLeft = echInputLeft;
	echOutputRight = echInputRight;

	/* Envoi des échantillons de sortie */
	HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
	HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right
}


void echo(void);
void echo(void){

	/* Reception des échantillons d'entrée */
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right

	//initialiser les buffer
	bufferInputLeft[INDEX] = echInputLeft ;
	bufferInputRight[INDEX] = echInputRight ;

	//calcule de la sortie
	echOutputLeft = bufferInputLeft[(INDEX) % BUFFER_SIZE_INPUT ] + (bufferInputLeft[(INDEX-4000) % BUFFER_SIZE_INPUT]*0.5);
	echOutputRight =  bufferInputRight[(INDEX) % BUFFER_SIZE_INPUT ] + (bufferInputRight[(INDEX-4000) % BUFFER_SIZE_INPUT]*0.5);

	if (INDEX==0){
		INDEX = BUFFER_SIZE_INPUT - 1 ;
	}
	else{
		INDEX --;
	}

	/* Envoi des échantillons de sortie */
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right

}

void reverb(void);
void reverb(void){

	/* Reception des échantillons d'entrée */
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right

	//initialiser les buffer
	bufferInputLeft[INDEX] = echInputLeft ;
	bufferInputRight[INDEX] = echInputRight ;
	bufferOutputLeft[INDEX] = echOutputLeft ;
	bufferOutputRight[INDEX] = echOutputRight ;

	//calcule de la sortie
	echOutputLeft = bufferInputLeft[(INDEX) % BUFFER_SIZE_INPUT] + (0.5 * bufferOutputLeft[(INDEX-4000) % BUFFER_SIZE_OUTPUT] ) ;
	echOutputRight = bufferInputRight[(INDEX) % BUFFER_SIZE_INPUT] + (0.5 * bufferOutputRight[(INDEX-4000) % BUFFER_SIZE_OUTPUT] ) ;

	if (INDEX==0){
		INDEX = BUFFER_SIZE_INPUT - 1 ;
	}
	else{
		INDEX --;
	}

	/* Envoi des échantillons de sortie */
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right

}


uint32_t calculNbEchPeriod(uint32_t frequence);
uint32_t calculNbEchPeriod(uint32_t frequence){
	return (AUDIOFREQ_16K / frequence );
}

uint32_t calculNbEchNote(float duree);
uint32_t calculNbEchNote(float duree){
	return (AUDIOFREQ_16K * duree);
}

void notePlayClassic(uint32_t frequence , float duree);
void notePlayClassic(uint32_t frequence , float duree){
	int16_t note;
	uint32_t k;

	for(k=0 ; k < calculNbEchNote(duree) ; k++)
	{
		note = AMPLITUDE * sin(2*PI*k/calculNbEchPeriod(frequence));

		/* Envoi des échantillons de sortie */
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);	// Left
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);	// Right

	}
}

void musicPlay(struct note musique[TAILLE_MUSIQUE]);
void musicPlay(struct note musique[TAILLE_MUSIQUE]){

	for(uint32_t i = 0 ; i < TAILLE_MUSIQUE ; i++ )
	{
		notePlayClassic(musique[i].freqNote , musique[i].dureeNote);
	}
}

void initSinusTable(void);
void initSinusTable(void){

	float coeff;

	    coeff = 2.0 * PI / BUFFER_SIZE_SINUS;

	    for (uint32_t i = 0; i < BUFFER_SIZE_SINUS; i++)
	    {
	    	sinusTable[i] = (int16_t)(AMPLITUDE * sinf(coeff * i));

	    }

}

void notePlayDDS(uint32_t frequence , float duree );
void notePlayDDS(uint32_t frequence , float duree ){


	int16_t note;
	uint32_t k,pas = 0;


	for(k=0 ; k < calculNbEchNote(duree) ; k++)
	{
		note = sinusTable[pas] ;
		pas = (pas + frequence) % BUFFER_SIZE_SINUS;

		/* Envoi des échantillons de sortie */
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);	// Left
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);	// Right



	}
}

void musicPlayDDS(struct note musique[TAILLE_MUSIQUE]);
void musicPlayDDS(struct note musique[TAILLE_MUSIQUE]){

	for(uint32_t i = 0 ; i < TAILLE_MUSIQUE ; i++ )
	{
		notePlayDDS(musique[i].freqNote , musique[i].dureeNote);

	}
}



void notePlayIIR(uint32_t frequence , float duree );
void notePlayIIR(uint32_t frequence, float duree)
{
    float omega = 2*PI*((float)frequence / AUDIOFREQ_16K); //pour choisir la freq d'oscilation
    float a1 = 2.0 *cosf(omega);
    float a2 = 1 ;

    float y1 = 100;
    float y2 = 50; //calculer a la main a partir de x(n) pour demmarer le systeme

    float y;
    int16_t note;

    for (uint32_t i = 0; i<calculNbEchNote(duree); i++) {


    y = a1*y1-a2*y2;

    y2 = y1;
    y1 = y; //vieillissement

    note = y;


    HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);    // Left
    HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);    // Right


    }
}

void musicPlayIIR(struct note musique[TAILLE_MUSIQUE]);
void musicPlayIIR(struct note musique[TAILLE_MUSIQUE])
{
	for(uint32_t i = 0 ; i < TAILLE_MUSIQUE ; i++ )
	{
		notePlayIIR(musique[i].freqNote , musique[i].dureeNote);
	}
}

void audioCreate(void)
{
	int16_t freq_350,freq_587,freq_1500;

	uint32_t pas=0;

	float omega = 2*PI*((float)1500 / AUDIOFREQ_16K); //pour choisir la freq d'oscilation 1500
    float a1 = 2.0 *cosf(omega);
	float a2 = 1 ;
	float y1 = 400;
	float y2 = 500;
	float y=0;

	for(uint32_t i=0 ; i < BUFFER_SIZE_SINUS ; i++)
	{

		freq_350 = 500 * sin(2*PI*i/(AUDIOFREQ_16K/350));

		freq_587 = sinusTable[pas] ;
		pas = (pas + 587) % BUFFER_SIZE_SINUS;

		 y = a1*y1-a2*y2;
		 y2 = y1; //vieillissement
		 y1 = y;
		 freq_1500 = y;


		audioTable[i]= freq_350 + freq_587 + freq_1500 ;

	}
}

void audioplay(void)
{
	int16_t note;

	for(uint32_t i = 0 ; i < BUFFER_SIZE_SINUS ; i++ )
	{
		note = audioTable[i];


		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);	// Left
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&note,1,SAI_WAIT);	// Right

	}

}



int main(void)
{
	SCB_EnableICache();
	SCB_EnableDCache();
	HAL_Init();
	BOARD_Init();

		//passThrough();
		//echo();
		//reverb();
		//TIME_START;
		//notePlayClassic(500,0.5);
		//TIME_STOP;

		//TIME_START;
		//musicPlay(musique);
		//TIME_STOP;

		initSinusTable();

		//notePlayDDS(500 , 0.5 );

		//musicPlayDDS(musique);

		//notePlayIIR( 500,  0.5);

		//musicPlayIIR(musique);

		audioCreate();

		while(1){
			audioplay();
		}



}


