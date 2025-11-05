
#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <algorithm>
#include <unordered_set>

using namespace std;

struct Nodo {
    string valor;
    vector<Nodo*> hijos;
    Nodo* padre;
    explicit Nodo(const string& v, Nodo* p = nullptr) : valor(v), padre(p) {}
};

class Arbol {
    private:
        Nodo* raiz;
        unordered_set<string> valores; //Para que no haya valores repetidos

    public:
        Arbol() : raiz(nullptr) {}

        bool tieneRaiz() const {return raiz != nullptr;}

        bool crearRaiz(const string& v) { 
            if(raiz != nullptr) {
                cout << "Error: La raiz:"<< raiz->valor<< "ya existe." << "\n";
            return false;
            }
            
            if (valores.count(v)) {
            cout << "El valor ya existe en el arbol, no se puede usar como raiz \n";
            return false;
        }
            raiz = new Nodo(v,nullptr);
            valores.insert(v);
            cout << "La raiz fue creada: " << v << "\n";
            return true;
    }

    Nodo* buscarNodo(const string& v) const {
        if(!raiz) return nullptr;
        queue<Nodo*>cola;
        cola.push(raiz);
        while (!cola.empty())
        {
            Nodo* actual = cola.front(); cola.pop();
            if(actual->valor == v) return actual;
            for(Nodo* h : actual->hijos) cola.push(h);
        }
        return nullptr;
    }

    bool crearHijo(const string& valorPadre, const string& valorHijo) { 
        if(!raiz){
            cout<< "Error: El arbol no tiene raiz. \n"; return false;
        }
        if(valores.count(valorHijo)) {
            cout << "Error: El valor ya existe en el arbol. \n";
            return false;
        }
        Nodo* p = buscarNodo(valorPadre);
        if (!p)
        {
            cout<<"No se encontro el nodo padre: " << valorPadre << "\n"; return false;
        }
        Nodo* hijo = new Nodo(valorHijo, p);
        p->hijos.push_back(hijo);
        valores.insert(valorHijo);
        cout<<"Hijo creado "<< valorHijo << " bajo el padre: " << valorPadre << "\n"; return true;
    }

    void imprimirArbol() const {
        if (!raiz) { cout << "El arbol esta vacío\n"; return; }
        imprimirRecursivo(raiz, "", true);
    }

    void recorridoPreorden() const {
        vector<string> salida;
        preordenRec(raiz, salida);
        imprimirRecorrido("Preorden:",salida);
    }

    void recorridoInorden() const { 
        if (!esBinario()) {
            cout << "El arbol no es binario, no se puede realizar recorrido inorden.\n";
            return;
        }
        vector<string> salida;
        inordenRec(raiz, salida);
        imprimirRecorrido("Inorden:",salida);
    }

    void recorridoPostorden() const { 
        vector<string> salida;
        postordenRec(raiz, salida);
        imprimirRecorrido("Postorden:",salida);
    }

    int altura() const {
        return alturaRec(raiz); }
    
    bool esBinario() const {
        return esBinarioRec(raiz); }
    
    bool contiene(const string& v) const {
        return valores.count(v) > 0;  }

 private:
        static void imprimirRecorrido(const string& nombre, const vector<string>& secuencia) { 
            cout << nombre << ": ";
            for (size_t i=0;i<secuencia.size(); ++i) {
                cout << secuencia[i] << (i +1 < secuencia.size() ? " " : "");
            }
            cout << "\n";
        }

        static void preordenRec(Nodo* n, vector<string>& salida) {
            if (!n) return;
            salida.push_back(n->valor);
            for (Nodo* h : n->hijos) 
                preordenRec(h, salida);
        }

        static void inordenRec(Nodo* n, vector<string>& salida) { 
            if (!n) return;
            Nodo* izquierdo =  nullptr;
            Nodo* derecho = nullptr;
            if (!n->hijos.empty()) izquierdo = n->hijos[0];
            if (n->hijos.size() >= 2) derecho = n->hijos[1];
            inordenRec(izquierdo, salida);
            salida.push_back(n->valor);
            inordenRec(derecho, salida);
        }

        static void postordenRec(Nodo* n, vector<string>& salida) {
            if (!n) return;
            for (Nodo* h : n->hijos)
                postordenRec(h, salida);
            salida.push_back(n->valor);
        }

        static int alturaRec(Nodo* n) {
            if (!n) return -1;
            int maxAltura = -1;
            for (Nodo* h : n->hijos) {
                maxAltura = max(maxAltura, alturaRec(h));
            }
            return maxAltura + 1;
        }

        static bool esBinarioRec(Nodo* n) {
            if (!n) return true;
            if (n->hijos.size() > 2) return false;
            for (Nodo* h : n->hijos) 
                if (!esBinarioRec(h)) return false;
            return true;
        }

        void imprimirRecursivo(Nodo* n, const string& prefijo, bool esUltimo) const {
            cout << prefijo;
            cout << (esUltimo ? "+-- " : "|-- ");
            cout << n->valor << "\n";
            string nuevoPrefijo = prefijo + (esUltimo ? "    " : "|   ");
            for (size_t i = 0; i < n->hijos.size(); ++i) {
                imprimirRecursivo(n->hijos[i], nuevoPrefijo, i + 1 == n->hijos.size());
            }
        }
};

static int leerEntero(){
    string linea;
    if(!getline(cin, linea)) return -1;
    while (!linea.empty() && (linea.back() == '\r' || linea.back() == '\n')) {
        linea.pop_back();
    }
    if (linea.empty()) return -1;
    try {
        return stoi(linea);
    } catch (...) {
        return -1;
    }
}

int main() { 
    ios ::sync_with_stdio(false);
    cin.tie(&cout); 

    Arbol A;
    while (true)
    {
    cout<<"==MENU DEL PROGRAMA== \n";
    cout<<"1.Crear nodo raiz \n";
    cout<<"2.Crear hijo \n";
    cout<<"3.Mostar el arbol \n";
    cout<<"4.Mostrar los recorridos (preorden, inorden, postorden) \n";
    cout<<"5.Mostrar la altura del arbol \n";
    cout<<"6.Verificar si el arbol es binario \n";
    cout<<"7.Buscar si un valor existe en el arbol \n";
    cout<<"0.Salir \n";
    cout<<"Ingrese una opcion: ";
    int opcion = leerEntero();

    if (opcion == 1){
        cout << "Ingrese el valor de la raiz: ";
        string v; getline(cin, v);
        A.crearRaiz(v);
    } else if (opcion == 2){ 
        cout<<"Ingrese el valor del padre: ";
        string padre ; getline (cin, padre);
        cout<<"Ingrese el valor del hijo: ";
        string hijo; getline (cin, hijo);
        A.crearHijo(padre, hijo);
    } else if (opcion == 3){
        A.imprimirArbol();
    } else if (opcion == 4){
        cout << "a)Preorden\n b)Inorden\n c)Postorden\n Elija a, b, c: ";
            string x; getline(cin, x);
            if (!x.empty() && (x[0]=='a'||x[0]=='A')) A.recorridoPreorden();
            else if (!x.empty() && (x[0]=='b'||x[0]=='B')) A.recorridoInorden();
            else if (!x.empty() && (x[0]=='c'||x[0]=='C')) A.recorridoPostorden();
            else cout << "Opción inválida.\n";
    } else if (opcion == 5){
        cout<<"La altura del arbol es: " << A.altura() << "\n";
    } else if (opcion == 6){
        bool b = A.esBinario();
        cout <<(b ? "si" : "No")<< ",";
        if (b){
            cout<<"el arbol es binario, no hay ningun nodo con mas de dos hijos \n";
        } else {
            cout<<"el arbol no es binario, algun nodo tiene mas de dos hijos \n";
        }
    } else if (opcion == 7){
        cout<<"Ingrese el valor a buscar: ";
        string valor; getline (cin, valor);
        if (A.contiene(valor)){
            cout<<"El valor "<< valor <<" existe en el arbol \n";
        } else {
            cout<<"El valor "<< valor <<" no existe en el arbol \n";
        }
    } else if (opcion == 0){
        cout<<"Saliendo del programa... \n";
        break;
    } else {
        cout<<"Opcion invalida. Intente de nuevo. \n";
    }
}
    return 0;
};