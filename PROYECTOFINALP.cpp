#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cstring>

using namespace std;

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
Vehiculo carriles[MAX_CARRILES][MAX_PROFUNDIDAD];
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
  struct tm* info = localtime(&t);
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
 double horas = (double)segundos / 3600.0;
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
  for (int i = 0; i < MAX_CARRILES; i++)
    f.read((char*)carriles[i], sizeof(Vehiculo) * MAX_PROFUNDIDAD);

  f.read((char*)&colaInicio, sizeof(int));
  f.read((char*)&colaFin,    sizeof(int));
  f.read((char*)&colaSize,   sizeof(int));
  f.read((char*)colaEspera,  sizeof(Vehiculo) * MAX_COLA);
  f.close();

  cout << "  Estado anterior cargado correctamente. :)\n";
  cout << "  [Sistema] Tasa anterior: Q" << tasaHora << " por hora.\n";
}

//LOGICA PARA LOS CARRILES, PILAS
//ESACIOS LIBRES
int espaciosLibres() {
  int ocupados = 0;
  for (int i = 0; i < MAX_CARRILES; i++)
    ocupados += tope[i];
  return (MAX_CARRILES * MAX_PROFUNDIDAD) - ocupados;
}

//RESPONDE CON EL CARRIL CON MAS ESPACIO LIBRE
int carrilConEspacio() {
    int mejor = -1;
    int maxLibre = 0;
    for (int i = 0; i < MAX_CARRILES; i++) {
        int libre = MAX_PROFUNDIDAD - tope[i];
        if (libre > maxLibre) {
            maxLibre = libre;
            mejor = i;
        }
    }
    return mejor;
}

//SE AGREGA EL VEHICULO AL TOPE DE EL CARRIL
bool entrarAlCarril(int carril, Vehiculo v) {
    if (tope[carril] >= MAX_PROFUNDIDAD) return false;
    carriles[carril][tope[carril]] = v;
    tope[carril]++;
    return true;
}

//BUSQUEDA DE CARRIL Y POSICION POR PLACA DEL VEHICULO
//VERDADERO SI LO ENCUETRA
bool buscarVehiculo(const char* placa, int& carrilIdx, int& posIdx) {
    for (int i = 0; i < MAX_CARRILES; i++) {
        for (int j = 0; j < tope[i]; j++) {
            if (strcmp(carriles[i][j].placa, placa) == 0 && carriles[i][j].activo) {
                carrilIdx = i;
                posIdx    = j;
                return true;
            }
        }
    }
    return false;
}

//SACAR UN VEHICULO DE UN CARRRIL
//DEVUELVE EL VEHICULO SACADO O UN VEHICULO CON PLACA VACIA SI FALLA
Vehiculo sacarVehiculo(const char* placa) {
    Vehiculo vacio;
    vacio.placa[0] = '\0';

    int ci = -1, pi = -1;
    if (!buscarVehiculo(placa, ci, pi)) return vacio;
//PARA LOS VEHICULOS QUE ESTAN EN LA POSICION PI+1 HASTA EL TOPE CI-1 QUE ESTAN BLQUEANDO
//SE SACAN TEMPORALMENTE "BUFFER", SACA Y REORGANIZA
Vehiculo buffer[MAX_PROFUNDIDAD];
    int cantBuffer = 0;
//SACA DESDE EL TOPE HASTA LLEGAR A PI
while (tope[ci] - 1 > pi) {
        int t = tope[ci] - 1;
        buffer[cantBuffer] = carriles[ci][t];
        cantBuffer++;
        tope[ci]--;
        guardarMovimiento("MOVIMIENTO", carriles[ci][t].placa);
    }

Vehiculo resultado = carriles[ci][pi];
    tope[ci]--;
for (int k = cantBuffer - 1; k >= 0; k--) {
        carriles[ci][tope[ci]] = buffer[k];
        tope[ci]++;
        guardarMovimiento("MOVIMIENTO", buffer[k].placa);
    }
    return resultado;
}

//CONSTRUCCION DE LA LOGICA DE ESPERA "COLA"
bool colaVacia() { return colaSize == 0; }
bool colaLlena() { return colaSize == MAX_COLA; }

void encolar(Vehiculo v) {
    if (colaLlena()) return;
    colaEspera[colaFin] = v;
    colaFin = (colaFin + 1) % MAX_COLA;
    colaSize++;
}

Vehiculo desencolar() {
    Vehiculo v = colaEspera[colaInicio];
    colaInicio = (colaInicio + 1) % MAX_COLA;
    colaSize--;
    return v;
}

//OPERACIONES PRINCIPALES
void registrarEntrada() {
    Vehiculo v;
    cout << "\n  Placa   : "; cin >> v.placa;
    cin.ignore();
    cout << "  Marca   : "; cin.getline(v.marca,  30);
    cout << "  Modelo  : "; cin.getline(v.modelo, 30);
    v.horaEntrada = time(NULL);
    v.horaSalida  = 0;
    v.activo      = true;

//SE VERIFICA SI NO ESTA ADENTRO YA
int ci, pi;
    if (buscarVehiculo(v.placa, ci, pi)) {
        cout << "  [Error] Ese vehiculo ya esta dentro del parqueo.\n";
        return;
    }

    int carril = carrilConEspacio();
    if (carril != -1) {
        entrarAlCarril(carril, v);
        guardarMovimiento("ENTRADA", v.placa);
        guardarEstado();
        cout << "  [OK] Vehiculo " << v.placa << " ingresado al carril " << carril + 1 << ".\n";
        cout << "       Hora de entrada: " << tiempoAString(v.horaEntrada) << "\n";
    } else {
          //SI EL PARQUE ESTA LLENO SE AGREGA A LA COLA
       encolar(v);
        guardarEstado();
        cout << "  [Cola] Parqueo lleno. Vehiculo " << v.placa
             << " en posicion " << colaSize << " de la cola.\n";
    }
}
void registrarSalida() {
    char placa[10];
    cout << "\n  Placa del vehiculo a retirar: "; cin >> placa;

    Vehiculo v = sacarVehiculo(placa);
    if (v.placa[0] == '\0') {
        cout << "  [Error] Vehiculo no encontrado en el parqueo.\n";
        return;
    }

    v.horaSalida = time(NULL);
    v.activo = false;
    long segundos = diffSegundos(v.horaEntrada, v.horaSalida);
    double precio = calcularPrecio(segundos);

    guardarMovimiento("SALIDA", v.placa);

  //PARA GUARDAR EL HISTORIAL DE SALIDAS
ofstream fh("historial.bin", ios::binary | ios::app);
    if (fh.is_open()) {
        fh.write((char*)&v, sizeof(Vehiculo));
        fh.close();
    }

//PARA EL TICKET DE SALIDA
cout << "\n  **** TICKET DE SALIDA **** \n";
    cout << "  Placa  : " << v.placa   << "\n";
    cout << "  Marca  : " << v.marca   << "\n";
    cout << "  Modelo : " << v.modelo  << "\n";
    cout << "  Entrada: " << tiempoAString(v.horaEntrada) << "\n";
    cout << "  Salida : " << tiempoAString(v.horaSalida)  << "\n";
    cout << "  Tiempo : "; mostrarTiempo(segundos); cout << "\n";
    cout << "  Total  : Q" << fixed << setprecision(2) << precio << "\n";
    cout << "  ----------\n";


//INGRESO A LOS QUE ESTAN EN LA COLA
if (!colaVacia()) {
        int carril = carrilConEspacio();
        if (carril != -1) {
            Vehiculo siguiente = desencolar();
            siguiente.horaEntrada = time(NULL);
            entrarAlCarril(carril, siguiente);
            guardarMovimiento("ENTRADA", siguiente.placa);
            cout << "\n  [Cola] Vehiculo " << siguiente.placa
                 << " ingresado desde la cola al carril " << carril + 1 << ".\n";
        }
    }

    guardarEstado();
}

void buscarVehiculoPorPlaca() {
    char placa[10];
    cout << "\n  Placa a buscar: "; cin >> placa;

    int ci = -1, pi = -1;
    if (!buscarVehiculo(placa, ci, pi)) {
        // Buscar en cola de espera
        for (int k = 0; k < colaSize; k++) {
            int idx = (colaInicio + k) % MAX_COLA;
            if (strcmp(colaEspera[idx].placa, placa) == 0) {
                cout << "  Vehiculo en cola de espera, posicion " << k + 1 << ".\n";
                cout << "  Llegada: " << tiempoAString(colaEspera[idx].horaEntrada) << "\n";
                return;
            }
        }
        cout << "  [Error] Vehiculo no encontrado.\n";
        return;
    }

    Vehiculo& v = carriles[ci][pi];
    long seg = diffSegundos(v.horaEntrada, time(NULL));
    cout << "\n  Placa  : " << v.placa  << "\n";
    cout << "  Marca  : " << v.marca  << "\n";
    cout << "  Modelo : " << v.modelo << "\n";
    cout << "  Carril : " << ci + 1  << ", posicion " << pi + 1 << "\n";
    cout << "  Tiempo : "; mostrarTiempo(seg); cout << "\n";
    cout << "  Precio estimado: Q" << fixed << setprecision(2) << calcularPrecio(seg) << "\n";
}

void mostrarEstadoParqueo() {
    cout << "\n  ======= ESTADO DEL PARQUEO =======\n";
    cout << "  Tasa actual: Q" << tasaHora << " por hora\n\n";
    for (int i = 0; i < MAX_CARRILES; i++) {
        cout << "  Carril " << i + 1 << " [" << tope[i] << "/" << MAX_PROFUNDIDAD << "]: ";
        if (tope[i] == 0) {
            cout << "(vacio)";
        } else {
            for (int j = 0; j < tope[i]; j++) {
                cout << carriles[i][j].placa;
                if (j < tope[i] - 1) cout << " | ";
            }
            cout << " <-- TOPE";
        }
        cout << "\n";
    }
    cout << "\n  Cola de espera (" << colaSize << " vehiculos): ";
    if (colaVacia()) {
        cout << "(vacia)";
    } else {
        for (int k = 0; k < colaSize; k++) {
            int idx = (colaInicio + k) % MAX_COLA;
            cout << colaEspera[idx].placa;
            if (k < colaSize - 1) cout << " -> ";
        }
    }
    cout << "\n  ***************************  n";
}

void cambiarTasa() {
    cout << "\n  Tasa actual: Q" << tasaHora << " por hora\n";
    cout << "  Nueva tasa (Q por hora): ";
    cin >> tasaHora;
    guardarEstado();
    cout << "  Tasa actualizada a Q" << tasaHora << " por hora.\n";
}


//PARA LA GENERACION DE REPORTES
//SE LEE EL HISTORIAL DE VEHICULOS EGRESADOS
//MUESTRA CUANTOS HAY Y LLENA LOS ARREGLOS
int leerHistorialHoy(Vehiculo* lista, int maxLista) {
    ifstream f("historial.bin", ios::binary);
    if (!f.is_open()) return 0;

    time_t ahora = time(NULL);
    struct tm* tmHoy = localtime(&ahora);
    int diaHoy = tmHoy->tm_mday;
    int mesHoy = tmHoy->tm_mon;
    int anioHoy = tmHoy->tm_year;

    int count = 0;
    Vehiculo v;
    while (f.read((char*)&v, sizeof(Vehiculo)) && count < maxLista) {
        struct tm* tmV = localtime(&v.horaSalida);
        if (tmV->tm_mday == diaHoy && tmV->tm_mon == mesHoy && tmV->tm_year == anioHoy) {
            lista[count++] = v;
        }
    }
    f.close();
    return count;
}

void generarReporteCSV() {
    Vehiculo lista[200];
    int n = leerHistorialHoy(lista, 200);

    if (n == 0) {
        cout << "  No hay vehiculos registrados hoy.\n";
        return;
    }

    double totalRecaudado = 0;
    long totalSegundos = 0;

    ofstream f("reporte.csv");
    f << "Placa,Marca,Modelo,Hora Entrada,Hora Salida,Tiempo(min),Cobro(Q)\n";
    for (int i = 0; i < n; i++) {
        long seg = diffSegundos(lista[i].horaEntrada, lista[i].horaSalida);
        double precio = calcularPrecio(seg);
        totalRecaudado += precio;
        totalSegundos  += seg;
        f << lista[i].placa << ","
          << lista[i].marca << ","
          << lista[i].modelo << ","
          << tiempoAString(lista[i].horaEntrada) << ","
          << tiempoAString(lista[i].horaSalida) << ","
          << seg / 60 << ","
          << fixed << setprecision(2) << precio << "\n";
    }
    f << "\nResumen del dia\n";
    f << "Total vehiculos:," << n << "\n";
    f << "Total recaudado:,Q" << fixed << setprecision(2) << totalRecaudado << "\n";
    f << "Promedio tiempo:," << (totalSegundos / n) / 60 << " minutos\n";
    f.close();
    cout << "  Reporte CSV generado: reporte.csv\n";
}

void generarReporteHTML() {
    Vehiculo lista[200];
    int n = leerHistorialHoy(lista, 200);

    if (n == 0) {
        cout << "  No hay vehiculos registrados hoy.\n";
        return;
    }

    double totalRecaudado = 0;
    long totalSegundos = 0;
    for (int i = 0; i < n; i++) {
        long seg = diffSegundos(lista[i].horaEntrada, lista[i].horaSalida);
        totalRecaudado += calcularPrecio(seg);
        totalSegundos  += seg;
    }
    long promSeg = totalSegundos / n;

    ofstream f("reporte.html");
    f << "<!DOCTYPE html><html lang='es'><head><meta charset='UTF-8'>\n";
    f << "<title>Reporte de Parqueo</title>\n";
    f << "<style>body{font-family:Arial;margin:20px;}";
    f << "table{border-collapse:collapse;width:100%;}";
    f << "th,td{border:1px solid #ccc;padding:8px;text-align:left;}";
    f << "th{background:#003366;color:white;}";
    f << "tr:nth-child(even){background:#f2f2f2;}";
    f << ".resumen{margin-top:20px;background:#e8f4e8;padding:15px;border-radius:5px;}";
    f << "</style></head><body>\n";
    f << "<h1>Reporte Diario de Parqueo</h1>\n";
    f << "<p>Generado: " << tiempoAString(time(NULL)) << "</p>\n";
    f << "<table><tr><th>Placa</th><th>Marca</th><th>Modelo</th>";
    f << "<th>Hora Entrada</th><th>Hora Salida</th><th>Tiempo</th><th>Cobro</th></tr>\n";

    for (int i = 0; i < n; i++) {
        long seg = diffSegundos(lista[i].horaEntrada, lista[i].horaSalida);
        double precio = calcularPrecio(seg);
        long h = seg/3600, m = (seg%3600)/60;
        f << "<tr><td>" << lista[i].placa << "</td>"
          << "<td>" << lista[i].marca  << "</td>"
          << "<td>" << lista[i].modelo << "</td>"
          << "<td>" << tiempoAString(lista[i].horaEntrada) << "</td>"
          << "<td>" << tiempoAString(lista[i].horaSalida)  << "</td>"
          << "<td>" << h << "h " << m << "m</td>"
          << "<td>Q" << fixed << setprecision(2) << precio << "</td></tr>\n";
    }
    f << "</table>\n";
    f << "<div class='resumen'>\n";
    f << "<h3>Resumen del Dia</h3>\n";
    f << "<p><b>Total de vehiculos:</b> " << n << "</p>\n";
    f << "<p><b>Total recaudado:</b> Q" << fixed << setprecision(2) << totalRecaudado << "</p>\n";
    f << "<p><b>Promedio de tiempo:</b> " << promSeg/3600 << "h " << (promSeg%3600)/60 << "m</p>\n";
    f << "</div></body></html>\n";
    f.close();
    cout << "  Reporte HTML generado: reporte.html\n";
}

//GENERA REPORTE EN FORMATO TXT 
void generarReportePDF() {
    Vehiculo lista[200];
    int n = leerHistorialHoy(lista, 200);

    if (n == 0) {
        cout << "  No hay vehiculos registrados hoy.\n";
        return;
    }

    double totalRecaudado = 0;
    long totalSegundos = 0;

    ofstream f("reporte.txt");
    f << "================================================\n";
    f << "       REPORTE DIARIO DE PARQUEO\n";
    f << "  Generado: " << tiempoAString(time(NULL)) << "\n";
    f << "================================================\n\n";
    f << left << setw(12) << "PLACA"
              << setw(15) << "MARCA"
              << setw(15) << "MODELO"
              << setw(12) << "TIEMPO"
              << "COBRO\n";
    f << string(60, '-') << "\n";

    for (int i = 0; i < n; i++) {
        long seg = diffSegundos(lista[i].horaEntrada, lista[i].horaSalida);
        double precio = calcularPrecio(seg);
        totalRecaudado += precio;
        totalSegundos  += seg;

        ostringstream tiempoStr;
        tiempoStr << seg/3600 << "h" << (seg%3600)/60 << "m";

        ostringstream precioStr;
        precioStr << "Q" << fixed << setprecision(2) << precio;

        f << left << setw(12) << lista[i].placa
                  << setw(15) << lista[i].marca
                  << setw(15) << lista[i].modelo
                  << setw(12) << tiempoStr.str()
                  << precioStr.str() << "\n";
    }

    f << "\n" << string(60, '=') << "\n";
    f << "Total vehiculos   : " << n << "\n";
    f << "Total recaudado   : Q" << fixed << setprecision(2) << totalRecaudado << "\n";
    long prom = totalSegundos / n;
    f << "Promedio de tiempo: " << prom/3600 << "h " << (prom%3600)/60 << "m\n";
    f << string(60, '=') << "\n";
    f.close();
    cout << "  Reporte PDF/TXT generado: reporte.txt\n";
    cout << "  Nota: se guarda como .txt; para convertir a PDF usa un visor de texto o\n";
    cout << "   la sincronizacion MySQL puede generarlo desde el servidor.\n";
}

//NUESTRA SINCRONIZACION CON  MYSQL
void sincronizarMySQL() {
    Vehiculo lista[500];
    int n = 0;

    // Leer TODO el historial (no solo hoy, para placas nuevas)
    ifstream fAll("historial.bin", ios::binary);
    Vehiculo v;
    while (fAll.read((char*)&v, sizeof(Vehiculo)) && n < 500)
        lista[n++] = v;
    fAll.close();

    // Calcular totales del dia de hoy
    time_t ahora = time(NULL);
    struct tm* tmHoy = localtime(&ahora);
    int diaHoy = tmHoy->tm_mday, mesHoy = tmHoy->tm_mon, anioHoy = tmHoy->tm_year;

    int totalHoy = 0;
    double montoHoy = 0;
    for (int i = 0; i < n; i++) {
        struct tm* tmV = localtime(&lista[i].horaSalida);
        if (tmV->tm_mday == diaHoy && tmV->tm_mon == mesHoy && tmV->tm_year == anioHoy) {
            totalHoy++;
            montoHoy += calcularPrecio(diffSegundos(lista[i].horaEntrada, lista[i].horaSalida));
        }
    }

//GENERACION DEL SCRIPT CN MYSQL
 ofstream sql("sincronizacion.sql");
    sql << "-- Script de sincronizacion generado: " << tiempoAString(ahora) << "\n";
    sql << "-- Ejecutar en MySQL: mysql -u root -p parqueo_db < sincronizacion.sql\n\n";

    sql << "CREATE DATABASE IF NOT EXISTS parqueo_db;\n";
    sql << "USE parqueo_db;\n\n";

    sql << "CREATE TABLE IF NOT EXISTS vehiculos (\n";
    sql << "  id INT AUTO_INCREMENT PRIMARY KEY,\n";
    sql << "  placa VARCHAR(10),\n";
    sql << "  marca VARCHAR(30),\n";
    sql << "  modelo VARCHAR(30),\n";
    sql << "  hora_entrada DATETIME,\n";
    sql << "  hora_salida  DATETIME,\n";
    sql << "  cobro DECIMAL(10,2)\n";
    sql << ");\n\n";

    sql << "CREATE TABLE IF NOT EXISTS resumen_diario (\n";
    sql << "  id INT AUTO_INCREMENT PRIMARY KEY,\n";
    sql << "  fecha DATE,\n";
    sql << "  total_vehiculos INT,\n";
    sql << "  monto_total DECIMAL(10,2)\n";
    sql << ");\n\n";

    // Insertar vehiculos del dia
    sql << "-- Insertar vehiculos del dia de hoy\n";
    for (int i = 0; i < n; i++) {
        struct tm* tmV = localtime(&lista[i].horaSalida);
        if (tmV->tm_mday == diaHoy && tmV->tm_mon == mesHoy && tmV->tm_year == anioHoy) {
            double precio = calcularPrecio(diffSegundos(lista[i].horaEntrada, lista[i].horaSalida));

            char bufE[30], bufS[30];
            struct tm* tmE = localtime(&lista[i].horaEntrada);
            strftime(bufE, sizeof(bufE), "%Y-%m-%d %H:%M:%S", tmE);
            struct tm* tmSal = localtime(&lista[i].horaSalida);
            strftime(bufS, sizeof(bufS), "%Y-%m-%d %H:%M:%S", tmSal);

            sql << "INSERT INTO vehiculos (placa,marca,modelo,hora_entrada,hora_salida,cobro) VALUES ("
                << "'" << lista[i].placa  << "',"
                << "'" << lista[i].marca  << "',"
                << "'" << lista[i].modelo << "',"
                << "'" << bufE << "',"
                << "'" << bufS << "',"
                << fixed << setprecision(2) << precio << ");\n";
        }
    }

//PARA EL RESUMEN DEL DIA

 char bufFecha[15];
    strftime(bufFecha, sizeof(bufFecha), "%Y-%m-%d", tmHoy);
    sql << "\n-- Resumen del dia\n";
    sql << "INSERT INTO resumen_diario (fecha, total_vehiculos, monto_total) VALUES ("
        << "'" << bufFecha << "'," << totalHoy << ","
        << fixed << setprecision(2) << montoHoy << ");\n";

    sql.close();

    cout << "\n  [OK] Script SQL generado: sincronizacion.sql\n";
    cout << "  Vehiculos hoy : " << totalHoy << "\n";
    cout << "  Monto hoy     : Q" << fixed << setprecision(2) << montoHoy << "\n";
    cout << "\n  Para importar a MySQL ejecuta:\n";
    cout << "    mysql -u root -p parqueo_db < sincronizacion.sql\n";
}




//CREACION DE MNUESTRO MENÚ
void mostrarMenu() {
    cout << "\n";
    cout << " CBIENVENIDO AL SISTEMA DE PARQUEO - Menu\n";
    cout << "------------------------------------------------\n";
    cout << "  1. Registrar entrada de vehiculo\n";
    cout << "  2. Registrar salida de vehiculo\n";
    cout << "  3. Buscar vehiculo por placa\n";
    cout << "  4. Ver estado del parqueo\n";
    cout << "  5. Cambiar tasa por hora\n";
    cout << "  6. Generar reportes (CSV / HTML / TXT)\n";
    cout << "  7. Sincronizar con MySQL\n";
    cout << "  0. Salir\n";
    cout << "  -----------------------------------------------\n";
    cout << "  Opcion: ";
}
int main() {
    //pra la inicializacion
    memset(tope, 0, sizeof(tope));
    memset(carriles, 0, sizeof(carriles));
    colaInicio = colaFin = colaSize = 0;

    cout << "\n  Bienvenido al Sistema de Parqueo\n";
    cout << "  Universidad Mariano Galvez\n";

    //para cargar nuestro estado previo
    cargarEstado();

    // Pedir tasa si no hay estado previo o confirmar la existente
    if (tasaHora <= 0) {
        cout << "\n  Ingrese la tasa por hora (Q): ";
        cin >> tasaHora;
        guardarEstado();
    } else {
        char resp;
        cout << "\n  Tasa vigente: Q" << tasaHora << "/hora. Desea cambiarla? (s/n): ";
        cin >> resp;
        if (resp == 's' || resp == 'S') {
            cout << "  Nueva tasa: Q";
            cin >> tasaHora;
            guardarEstado();
        }
    }

    int opcion;
    do {
        mostrarMenu();
        cin >> opcion;
        switch (opcion) {
            case 1: registrarEntrada(); break;
            case 2: registrarSalida(); break;
            case 3: buscarVehiculoPorPlaca(); break;
            case 4: mostrarEstadoParqueo(); break;
            case 5: cambiarTasa();  break;
            case 6:
                generarReporteCSV();
                generarReporteHTML();
                generarReportePDF();
                break;
            case 7: sincronizarMySQL();     break;
            case 0: cout << "  FIN DEL PROGRAMA\n"; break;
            default: cout << "  Opcion no valida Xb.\n";
        }
    } while (opcion != 0);

    return 0;
}
