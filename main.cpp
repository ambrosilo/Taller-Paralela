#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>
#include <iomanip>
#include <ctime>      
#include <omp.h>       
#include "api.h"

using namespace std;

// Estructura para guardar una venta ya validada
struct Venta {
    int pais;               // 0=Chile, 1=Colombia, 2=Ecuador
    string id_cliente;      // UUID del cliente
    string id_boleta;       // UUID de la boleta 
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

// Clave para agrupar: país + id_cliente
struct ClaveAcumulacion {
    int pais;
    string id_cliente;
    
    bool operator==(const ClaveAcumulacion& otra) const {
        return pais == otra.pais && id_cliente == otra.id_cliente;
    }
};

// Función hash para poder usar unordered_map con ClaveAcumulacion
struct HashClave {
    size_t operator()(const ClaveAcumulacion& k) const {
        return hash<int>()(k.pais) ^ (hash<string>()(k.id_cliente) << 1);
    }
};

// Convierte el código de país al nombre que espera la API
string nombrePais(int codigo) {
    switch (codigo) {
        case 0: return "chile";
        case 1: return "colombia";
        case 2: return "ecuador";
        default: return "";
    }
}

// Extrae solo la fecha (YYYY-MM-DD) de "YYYY-MM-DD HH:MM:SS"
string soloFecha(const string& fechaHora) {
    return fechaHora.substr(0, 10);
}

string restarDias(const string& fecha, int dias) {
    std::tm tm = {};
    std::istringstream ss(fecha);
    ss >> std::get_time(&tm, "%Y-%m-%d");
    std::time_t t = std::mktime(&tm);
    t -= dias * 24 * 3600;
    std::tm* tm_resultado = std::localtime(&t);   // <-- nombre cambiado
    char buffer[11];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", tm_resultado);
    return string(buffer);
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

        // Ignorar la primera línea si es el encabezado
        if (numeroLinea == 1 && linea.find("pais") != string::npos) {
            continue;
        }

        stringstream ss(linea);
        string campoPais, idCliente, idBoleta, fechaHora, campoMonto;
        
        // Leer los 5 campos separados por punto y coma
        getline(ss, campoPais, ';');
        getline(ss, idCliente, ';');
        getline(ss, idBoleta, ';');
        getline(ss, fechaHora, ';');
        getline(ss, campoMonto, ';');

        // Quitar comillas de cada campo
        auto quitarComillas = [](string& s) {
            if (!s.empty() && s.front() == '"') s.erase(0, 1);
            if (!s.empty() && s.back() == '"') s.pop_back();
        };
        quitarComillas(campoPais);
        quitarComillas(idCliente);
        quitarComillas(idBoleta);
        quitarComillas(fechaHora);
        quitarComillas(campoMonto);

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
        //  === PROCESAMIENTO REAL ===
    cout << "\n=== Autenticando en la API ===" << endl;
    string token = obtenerTokenJWT();
    if (token.empty()) {
        cerr << "No se pudo obtener el token. Abortando." << endl;
        return 1;
    }
    cout << "Token obtenido correctamente." << endl;



        // === PROCESAMIENTO PARALELO CON OPENMP ===
    cout << "\n=== Procesando " << ventasValidas.size() << " ventas (paralelo) ===" << endl;

    // Caché de tasas compartida entre hilos
    unordered_map<string, double> cacheTasas;
    // Acumuladores locales por hilo (evita condiciones de carrera en la suma)
    int numHilos = omp_get_max_threads();
    vector<unordered_map<ClaveAcumulacion, double, HashClave>> acumuladoresLocales(numHilos);
  // Mapa global para acumular los totales combinados de todos los hilos
    unordered_map<ClaveAcumulacion, double, HashClave> totales;
    double inicioParalelo = omp_get_wtime();

    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < ventasValidas.size(); i++) {
        int hilo = omp_get_thread_num();
        const Venta& v = ventasValidas[i];
        string paisStr = nombrePais(v.pais);
        string fecha = soloFecha(v.fecha_hora);
        string claveCache = paisStr + "|" + fecha;

        double tasa = -1.0;
        bool tasaEncontrada = false;

        // Buscar en caché (sección crítica)
        #pragma omp critical(cache)
        {
            auto it = cacheTasas.find(claveCache);
            if (it != cacheTasas.end()) {
                tasa = it->second;
                tasaEncontrada = true;
            }
        }

        // Si no está en caché, consultar la API
        if (!tasaEncontrada) {
            tasa = consultarTipoCambio(token, paisStr, fecha);

            // Si falla, buscar hacia atrás hasta 7 días
            if (tasa <= 0) {
                for (int dias = 1; dias <= 7; dias++) {
                    string fechaAnterior = restarDias(fecha, dias);
                    double tasaAnterior = consultarTipoCambio(token, paisStr, fechaAnterior);
                    if (tasaAnterior > 0) {
                        tasa = tasaAnterior;
                        break;
                    }
                }
            }

            // Guardar en caché (sección crítica)
            if (tasa > 0) {
                #pragma omp critical(cache)
                {
                    cacheTasas[claveCache] = tasa;
                }
            }
        }

        // Si aún no hay tasa, ignorar la venta
        if (tasa <= 0) {
            #pragma omp critical(errores)
            {
                cerr << "Advertencia: No se encontró tasa para " 
                     << paisStr << " " << fecha << ". Venta ignorada." << endl;
            }
            continue;
        }

        // Convertir y acumular en el acumulador local del hilo
        double montoUSD = v.monto_local / tasa;
        ClaveAcumulacion clave{v.pais, v.id_cliente};
        acumuladoresLocales[hilo][clave] += montoUSD;
    }

    double finParalelo = omp_get_wtime();
    cout << "Tiempo de procesamiento paralelo: " << (finParalelo - inicioParalelo) << " segundos" << endl;

    // Combinar acumuladores locales en el mapa global
    
    for (const auto& acumulador : acumuladoresLocales) {
        for (const auto& par : acumulador) {
            totales[par.first] += par.second;
        }
    }
    // === GENERAR ARCHIVO DE SALIDA ===
    cout << "\n=== Generando archivo de salida ===" << endl;
    ofstream salida("resumen_ventas_usd.csv");
    if (!salida.is_open()) {
        cerr << "Error: No se pudo crear resumen_ventas_usd.csv" << endl;
        return 1;
    }

    // Convertir a vector para ordenar
    vector<pair<ClaveAcumulacion, double>> resultados(totales.begin(), totales.end());
    sort(resultados.begin(), resultados.end(), [](const auto& a, const auto& b) {
        if (a.first.pais != b.first.pais) return a.first.pais < b.first.pais;
        return a.first.id_cliente < b.first.id_cliente;
    });

    salida << "pais,id_cliente,total_usd" << endl;
    for (const auto& r : resultados) {
        salida << r.first.pais << "," << r.first.id_cliente << "," 
               << fixed << setprecision(2) << r.second << endl;
    }
    salida.close();

    cout << "Archivo resumen_ventas_usd.csv generado con " 
         << resultados.size() << " registros." << endl;

    // Mostrar resultados en consola
    cout << "\n=== Totales por cliente/país (USD) ===" << endl;
    for (const auto& r : resultados) {
        cout << "País " << r.first.pais << " | Cliente " 
             << r.first.id_cliente.substr(0, 8) << "... | USD " 
             << fixed << setprecision(2) << r.second << endl;
    }
    return 0;
}
