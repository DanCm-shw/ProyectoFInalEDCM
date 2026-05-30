#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <csstring>

using namespace std:

//Declaración de constantes
cons int MAX_CARRILES =3;
const int MACX_PROFUNDIDAD =4;
const iot MAX_COLA =20;


//CARRI
struct Vehiculo {
  char placa [10];
  char marca [30];
  char modelo[30];
  time_t horaEntrada;
  time_t horaSalida;
  bool activo; // en esta parte cuabdo el carro este adentro sera verdaderp y cuando salga sera falso
};

//LA ESTRUCTURA PARA EL ARCHIVO EN FORMATO BINARIO
struct RegistroMovimiento{
  char tipo[20];   //  Esta sera de tres tipos, emtrada, salida y movimiento
  char placa[10];
  time_t  momento;
};  

//NUESTRAS VARIABLES GLOBALE
//cada carril actuara como una pila
Vehiculo cariiles[MAX_CARRILES][MAX_PROFUNDIDAD];
int tope[MAX_CARRILES];    //Esto es apra asber el numero carriles hay en cada carril

//para la cola de espera
Vehiculo colaEspera[MAX_COLA];
int colaInicio =0;
int colaFin =0;
int colaSize =0;

double tasaHora = 10.0; //Q por H

//FUNCIONES
string tiempoAString(time_t t){
  char buf[50];
  struct tm* info = localime(&t);
  strftime(buf, sizeof(buf),"%d/%m/%Y %H:%M:%S", info);
  return string(buf);
  }

//Diferencia de segundos entre dos "time_t"
long diffSegundos(time_t inicio, time_t fin){
  return(long)difftime(fin, inicio);
}

//MUESTRA DE DATOS, HORAS Y MINUTOS MOSTRADOS EN SEGUNDOS
void mostrarTiempo(long segundos) {
  long h = segundos / 3600;
  long m = (segundos % 3600)/60;
  long s = segundos % 60;
  cout<< h << " h" <<m<< " m" << s << "s";
}
//Calculo del precio el tiempo esta en H 
double calcularPrecio(long segundos){
 doubke horas = (double)segundos / 3600.0;
  //redondeo
  int horasFraccion = (int)horas;
  if(horas > horasFraccion) horasFraccion++;
  if(horasFraccion < 1) horasFraccion =1;
  return horasFraccion*tasaHora;
}

//PERSISTENCIA
void guardarMovimiento(const char* tipo, const char* placa) {
  RegistroMovimiento reg;
  strncpy(reg.tipo,   tipo,  19);  reg.tipo[19]  = '\0';
  strncpy(reg.placa,  placa, 9);   reg.placa[9]  = '\0';
  reg.momento = time(NULL);

  ofstream f("movimientos.bin", ios::binary | ios::app);
  if (f.is_open()) {
    f.write((char*)&reg, sizeof(RegistroMovimiento));
    f.close();
  }
}

//GUARDADO DEL ESTADO COMPLETO DEL PARQUEO EN BINARIO
void guardarEstado() {
  ofstream f("estado.bin", ios::binary | ios::trunc);
  if (!f.is_open()) return;

//PARA GUARDAR TASA
f.write((char*)&tasaHora, sizeof(double));

//PARA GUARDAR CARRILES
f.write((char*)tope, sizeof(tope));
for (int i = 0; i < MAX_CARRILES; i++)
  f.write((char*)carriles[i], sizeof(Vehiculo) * MAX_PROFUNDIDAD);

//PARA GUARDAR COLA
f.write((char*)&colaInicio, sizeof(int));
f.write((char*)&colaFin, sizeof(int));
f.write((char*)&colaSize, sizeof(int));
f.write((char*)&colaEspera, sizeof(Vehiculo)* MAX_COLA);

f.close();
}
//CARGAR ESTADO DESDE EL ARCHIVO BINARIO
void cargarEstado(){
  ifstream f("estado.bin", ios::binary);
  if (!f.is_open()) return;
  f.read((char*)&tasaHora, sizeof(double));
  f.read((char*)tope, sizeof(tope));
}
