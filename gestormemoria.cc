#include <fstream>
#include <vector>
#include <iostream>
using namespace std;

const int MEMORIA_TOTAL = 2000;
const int UNIDAD = 100;
const int ANCHO_UNIDAD = 4;

struct Peticion{
	string nombre;
	int momento;
	int cantidad;
	int duracion;
};

struct Elemento{
	int inicio;
	string ocupante;
	int longitud;
	int restante;
};

int redondearUnidad(int cantidad){
	return ((cantidad + UNIDAD - 1) / UNIDAD) * UNIDAD;
}

bool peticionValida(const Peticion &peticion){
	return peticion.momento >= 0
		&& peticion.cantidad > 0
		&& peticion.cantidad <= MEMORIA_TOTAL
		&& peticion.duracion > 0;
}

bool leerPeticion(ifstream &flujo, Peticion &peticion){
	bool leida = false;
	if(flujo >> peticion.nombre >> peticion.momento >> peticion.cantidad >> peticion.duracion){
		leida = true;
	}
	return leida;
}

void registrarPeticion(vector<Peticion> &pendientes, Peticion peticion){
	peticion.cantidad = redondearUnidad(peticion.cantidad);
	if(peticionValida(peticion)){
		pendientes.push_back(peticion);
	}
	else{
		cout << "Proceso " << peticion.nombre << " descartado: datos no validos" << endl;
	}
}

bool leerPeticiones(string ruta, vector<Peticion> &pendientes){
	ifstream entrada(ruta);
	bool abierto = false;
	Peticion actual;
	if(entrada.is_open()){
		abierto = true;
		while(leerPeticion(entrada, actual)){
			registrarPeticion(pendientes, actual);
		}
	}
	return abierto;
}

void imprimirPeticion(const Peticion &peticion){
	cout << peticion.nombre << " "
		<< peticion.momento << " "
		<< peticion.cantidad << " "
		<< peticion.duracion << endl;
}

void imprimirPeticiones(const vector<Peticion> &pendientes){
	cout << "Peticiones leidas del fichero (memoria redondeada a la unidad de asignacion)" << endl;
	for(Peticion peticion : pendientes){
		imprimirPeticion(peticion);
	}
	cout << endl;
}

void iniciarMemoria(vector<Elemento> &particiones){
	particiones.push_back({0, "", MEMORIA_TOTAL, 0});
}

bool esHueco(const Elemento &elemento){
	return elemento.ocupante == "";
}

bool estaVacia(const vector<Elemento> &particiones){
	return particiones.size() == 1 && esHueco(particiones[0]);
}

bool cabe(const Elemento &elemento, const Peticion &peticion){
	return esHueco(elemento) && peticion.cantidad <= elemento.longitud;
}

bool esMayorQueElegido(const vector<Elemento> &particiones, int candidato, int elegido){
	return elegido == -1 || particiones[candidato].longitud > particiones[elegido].longitud;
}

bool esMenorQueElegido(const vector<Elemento> &particiones, int candidato, int elegido){
	return elegido == -1 || particiones[candidato].longitud < particiones[elegido].longitud;
}

int buscarPeorHueco(const vector<Elemento> &particiones, const Peticion &peticion){
	int elegido = -1;
	for(int i = 0; i < particiones.size(); i++){
		if(cabe(particiones[i], peticion) && esMayorQueElegido(particiones, i, elegido)){
			elegido = i;
		}
	}
	return elegido;
}

int buscarMejorHueco(const vector<Elemento> &particiones, const Peticion &peticion){
	int elegido = -1;
	for(int i = 0; i < particiones.size(); i++){
		if(cabe(particiones[i], peticion) && esMenorQueElegido(particiones, i, elegido)){
			elegido = i;
		}
	}
	return elegido;
}

int buscarHueco(const vector<Elemento> &particiones, const Peticion &peticion, string algoritmo){
	int indice;
	if(algoritmo == "peor"){
		indice = buscarPeorHueco(particiones, peticion);
	}
	else{
		indice = buscarMejorHueco(particiones, peticion);
	}
	return indice;
}

void asignarCompleto(vector<Elemento> &particiones, int indice, const Peticion &peticion){
	particiones[indice].ocupante = peticion.nombre;
	particiones[indice].restante = peticion.duracion;
}

void partirHueco(vector<Elemento> &particiones, int indice, const Peticion &peticion){
	Elemento nuevo;
	nuevo.inicio = particiones[indice].inicio;
	nuevo.ocupante = peticion.nombre;
	nuevo.longitud = peticion.cantidad;
	nuevo.restante = peticion.duracion;
	particiones[indice].inicio += nuevo.longitud;
	particiones[indice].longitud -= nuevo.longitud;
	particiones.insert(particiones.begin() + indice, nuevo);
}

void asignar(vector<Elemento> &particiones, int indice, const Peticion &peticion){
	if(particiones[indice].longitud == peticion.cantidad){
		asignarCompleto(particiones, indice, peticion);
	}
	else{
		partirHueco(particiones, indice, peticion);
	}
}

bool intentarCargar(vector<Elemento> &particiones, const Peticion &peticion, string algoritmo){
	bool cargada = false;
	int indice = buscarHueco(particiones, peticion, algoritmo);
	if(indice != -1){
		asignar(particiones, indice, peticion);
		cargada = true;
	}
	return cargada;
}

bool cargarPendientes(vector<Elemento> &particiones, vector<Peticion> &pendientes, int reloj, string algoritmo){
	bool huboEntrada = false;
	int i = 0;
	while(i < pendientes.size()){
		if(pendientes[i].momento <= reloj && intentarCargar(particiones, pendientes[i], algoritmo)){
			pendientes.erase(pendientes.begin() + i);
			huboEntrada = true;
		}
		else{
			i++;
		}
	}
	return huboEntrada;
}

bool avanzarElemento(Elemento &elemento){
	bool termina = false;
	if(!esHueco(elemento)){
		elemento.restante--;
		if(elemento.restante == 0){
			elemento.ocupante = "";
			termina = true;
		}
	}
	return termina;
}

bool avanzarProcesos(vector<Elemento> &particiones){
	bool alguno = false;
	for(int i = 0; i < particiones.size(); i++){
		if(avanzarElemento(particiones[i])){
			alguno = true;
		}
	}
	return alguno;
}

void unirConAnterior(vector<Elemento> &particiones, int indice){
	particiones[indice - 1].longitud += particiones[indice].longitud;
	particiones.erase(particiones.begin() + indice);
}

void unirHuecos(vector<Elemento> &particiones){
	int i = 1;
	while(i < particiones.size()){
		if(esHueco(particiones[i]) && esHueco(particiones[i - 1])){
			unirConAnterior(particiones, i);
		}
		else{
			i++;
		}
	}
}

bool liberarTerminados(vector<Elemento> &particiones){
	bool huboSalida = avanzarProcesos(particiones);
	unirHuecos(particiones);
	return huboSalida;
}

string etiqueta(const Elemento &elemento){
	string texto;
	if(esHueco(elemento)){
		texto = "hueco";
	}
	else{
		texto = elemento.ocupante;
	}
	return texto;
}

void escribirParticion(ofstream &salida, const Elemento &elemento){
	salida << " [" << elemento.inicio << " " << etiqueta(elemento) << " " << elemento.longitud << "]";
}

void escribirEstado(ofstream &salida, int reloj, const vector<Elemento> &particiones){
	salida << reloj;
	for(Elemento elemento : particiones){
		escribirParticion(salida, elemento);
	}
	salida << endl;
}

int anchoParticion(const Elemento &elemento){
	return elemento.longitud / UNIDAD * ANCHO_UNIDAD;
}

int contarCifras(int numero){
	int cifras = 1;
	while(numero >= 10){
		numero = numero / 10;
		cifras++;
	}
	return cifras;
}

void dibujarCaracteres(char caracter, int cantidad){
	for(int i = 0; i < cantidad; i++){
		cout << caracter;
	}
}

void dibujarNombre(const string &nombre, int ancho){
	for(int i = 0; i < ancho; i++){
		if(i < nombre.size()){
			cout << nombre[i];
		}
		else{
			cout << '#';
		}
	}
}

void dibujarParticion(const Elemento &elemento){
	cout << "|";
	if(esHueco(elemento)){
		dibujarCaracteres('.', anchoParticion(elemento));
	}
	else{
		dibujarNombre(elemento.ocupante, anchoParticion(elemento));
	}
}

void dibujarBarra(const vector<Elemento> &particiones){
	for(Elemento elemento : particiones){
		dibujarParticion(elemento);
	}
	cout << "|" << endl;
}

void dibujarRegla(const vector<Elemento> &particiones){
	for(Elemento elemento : particiones){
		cout << elemento.inicio;
		dibujarCaracteres(' ', anchoParticion(elemento) + 1 - contarCifras(elemento.inicio));
	}
	cout << MEMORIA_TOTAL << endl;
}

void mostrarGrafico(int reloj, const vector<Elemento> &particiones){
	cout << "Instante " << reloj << endl;
	dibujarBarra(particiones);
	dibujarRegla(particiones);
	cout << endl;
}

void mostrarLeyenda(string algoritmo){
	cout << "Simulacion con el algoritmo del " << algoritmo << " hueco" << endl;
	cout << "Cada " << ANCHO_UNIDAD << " caracteres equivalen a " << UNIDAD
		<< " unidades de memoria. # proceso, . hueco" << endl << endl;
}

void registrarEstado(ofstream &salida, int reloj, const vector<Elemento> &particiones){
	escribirEstado(salida, reloj, particiones);
	mostrarGrafico(reloj, particiones);
}

void ejecutarSimulacion(ofstream &salida, vector<Peticion> &pendientes, string algoritmo){
	vector<Elemento> particiones;
	int reloj;
	bool huboEntrada;
	bool huboSalida;

	iniciarMemoria(particiones);
	mostrarLeyenda(algoritmo);
	reloj = 1;
	huboSalida = false;
	while(!pendientes.empty() || !estaVacia(particiones)){
		huboEntrada = cargarPendientes(particiones, pendientes, reloj, algoritmo);
		if(huboEntrada || huboSalida){
			registrarEstado(salida, reloj, particiones);
		}
		huboSalida = liberarTerminados(particiones);
		reloj++;
	}
	if(huboSalida){
		registrarEstado(salida, reloj, particiones);
	}
}

void simular(vector<Peticion> pendientes, string algoritmo){
	ofstream salida("particiones.txt");
	if(salida.is_open()){
		ejecutarSimulacion(salida, pendientes, algoritmo);
		cout << "Resultado guardado en particiones.txt" << endl << endl;
	}
	else{
		cout << "Error al crear el fichero particiones.txt" << endl;
	}
}

void mostrarMenu(){
	cout << "GESTOR DE MEMORIA" << endl;
	cout << "1. Peor hueco" << endl;
	cout << "2. Mejor hueco" << endl;
	cout << "0. Salir" << endl;
	cout << "Opcion: ";
}

string pedirAlgoritmo(){
	string opcion;
	string algoritmo = "";
	while(algoritmo == ""){
		mostrarMenu();
		if(cin >> opcion){
			if(opcion == "1"){
				algoritmo = "peor";
			}
			else if(opcion == "2"){
				algoritmo = "mejor";
			}
			else if(opcion == "0"){
				algoritmo = "salir";
			}
			else{
				cout << "Opcion no valida" << endl << endl;
			}
		}
		else{
			algoritmo = "salir";
		}
	}
	cout << endl;
	return algoritmo;
}

void ejecutarMenu(const vector<Peticion> &pendientes){
	string algoritmo = pedirAlgoritmo();
	while(algoritmo != "salir"){
		simular(pendientes, algoritmo);
		algoritmo = pedirAlgoritmo();
	}
}

int main(int argc, char *argv[]){
	vector<Peticion> pendientes;
	bool leido;
	if(argc == 2){
		leido = leerPeticiones(argv[1], pendientes);
		if(leido){
			imprimirPeticiones(pendientes);
			ejecutarMenu(pendientes);
		}
		else{
			cout << "Error al leer el fichero " << argv[1] << endl;
		}
	}
	else{
		cout << "Error en los argumentos" << endl;
	}
	return 0;
}
