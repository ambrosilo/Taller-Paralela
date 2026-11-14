#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_set>

using namespace std;

// Estructura para guardar una venta ya validada
struct Venta {
    int pais;               // 0=Chile, 1=Colombia, 2=Ecuador
    string id_cliente;      // UUID del cliente
    string id_boleta;       // UUID de la boleta (único en todo el archivo)
    string fecha_hora;      // Formato "YYYY-MM-DD HH:MM:SS"
    double monto_local;     // Monto en moneda local
};

// Función para validar que el país sea 0, 1 o 2
bool paisValido(int pais) {
    return pais >= 0 && pais <= 2;
}

// Función para validar el formato de fecha "YYYY-MM-DD HH:MM:SS"

bool fechaValida(const string& fecha) {
    if (fecha.length() != 19) return false;
    if (fecha[4] != '-' || fecha[7] != '-' || fecha[10] != ' ' || 
        fecha[13] != ':' || fecha[16] != ':') return false;

    return true;
}

// Función para validar que la fecha esté dentro del rango 2023-2025
bool fechaEnRango(const string& fecha) {
    // Extraemos el año de la fecha 
    int anio = stoi(fecha.substr(0, 4));
    return anio >= 2023 && anio <= 2025;
}

int main() {
    string nombreArchivo = "ventas.csv";
    ifstream archivo(nombreArchivo);
    
    if (!archivo.is_open()) {
        cerr << "Error: No se pudo abrir el archivo " << nombreArchivo << endl;
        return 1;
    }

    vector<Venta> ventasValidas;
    unordered_set<string> boletasVistas;  // Para detectar duplicados
    string linea;
    int numeroLinea = 0;
    int errores = 0;

    while (getline(archivo, linea)) {
        numeroLinea++;
        
        // Ignorar líneas vacías
        if (linea.empty()) continue;

        stringstream ss(linea);
        string campoPais, idCliente, idBoleta, fechaHora, campoMonto;
        
        // Leer los 5 campos separados por coma
        getline(ss, campoPais, ',');
        getline(ss, idCliente, ',');
        getline(ss, idBoleta, ',');
        getline(ss, fechaHora, ',');
        getline(ss, campoMonto, ',');

        // Validar que todos los campos existan
        if (campoPais.empty() || idCliente.empty() || idBoleta.empty() || 
            fechaHora.empty() || campoMonto.empty()) {
            cerr << "Línea " << numeroLinea << ": campos incompletos. Ignorada." << endl;
            errores++;
            continue;
        }

        // Convertir país a entero
        int pais;
        try {
            pais = stoi(campoPais);
        } catch (...) {
            cerr << "Línea " << numeroLinea << ": país no numérico. Ignorada." << endl;
            errores++;
            continue;
        }

        // Validar país
        if (!paisValido(pais)) {
            cerr << "Línea " << numeroLinea << ": país inválido (" << pais << "). Ignorada." << endl;
            errores++;
            continue;
        }

        // Validar formato de fecha
        if (!fechaValida(fechaHora)) {
            cerr << "Línea " << numeroLinea << ": formato de fecha inválido. Ignorada." << endl;
            errores++;
            continue;
        }

        // Validar rango de fecha
        if (!fechaEnRango(fechaHora)) {
            cerr << "Línea " << numeroLinea << ": fecha fuera de rango 2023-2025. Ignorada." << endl;
            errores++;
            continue;
        }

        // Convertir monto a double
        double monto;
        try {
            monto = stod(campoMonto);
        } catch (...) {
            cerr << "Línea " << numeroLinea << ": monto no numérico. Ignorada." << endl;
            errores++;
            continue;
        }

        // Validar monto positivo
        if (monto <= 0) {
            cerr << "Línea " << numeroLinea << ": monto no positivo (" << monto << "). Ignorada." << endl;
            errores++;
            continue;
        }

        // Validar boleta duplicada
        if (boletasVistas.count(idBoleta) > 0) {
            cerr << "Línea " << numeroLinea << ": boleta duplicada (" << idBoleta << "). Ignorada." << endl;
            errores++;
            continue;
        }

        // Si pasa todas las validaciones, la guardamos
        boletasVistas.insert(idBoleta);
        Venta v;
        v.pais = pais;
        v.id_cliente = idCliente;
        v.id_boleta = idBoleta;
        v.fecha_hora = fechaHora;
        v.monto_local = monto;
        ventasValidas.push_back(v);
    }

    archivo.close();

    
    cout << "=== Resumen de lectura ===" << endl;
    cout << "Líneas procesadas: " << numeroLinea << endl;
    cout << "Ventas válidas: " << ventasValidas.size() << endl;
    cout << "Ventas con errores: " << errores << endl;

    
    cout << "\n=== Ventas válidas ===" << endl;
    for (const auto& v : ventasValidas) {
        cout << "País: " << v.pais 
             << " | Cliente: " << v.id_cliente.substr(0, 8) << "..."
             << " | Fecha: " << v.fecha_hora 
             << " | Monto: " << v.monto_local << endl;
    }

    return 0;
}