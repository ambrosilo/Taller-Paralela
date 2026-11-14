#include "api.h"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <cstdlib>
#include <sstream>

using json = nlohmann::json;

// Callback para que curl escriba la respuesta en un string
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t totalSize = size * nmemb;
    std::string* str = static_cast<std::string*>(userp);
    str->append(static_cast<char*>(contents), totalSize);
    return totalSize;
}

std::string obtenerTokenJWT() {
    const char* email = std::getenv("API_EMAIL");
    const char* rut = std::getenv("API_RUT");
    
    if (!email || !rut) {
        std::cerr << "Error: Variables de entorno API_EMAIL y API_RUT no configuradas." << std::endl;
        return "";
    }

    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "Error: No se pudo inicializar curl." << std::endl;
        return "";
    }

    std::string response;
    std::string url = "https://api.sebastian.cl/cpyd/v1/login/authenticate";
    
    // Construir el cuerpo JSON manualmente
    std::string body = R"({"email":")" + std::string(email) + R"(","apiKey":")" + std::string(rut) + R"("})";

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, "accept: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        std::cerr << "Error en la petición de autenticación: " << curl_easy_strerror(res) << std::endl;
        return "";
    }

    try {
        json j = json::parse(response);
        if (j.contains("jwt")) {
            return j["jwt"].get<std::string>();
        } else {
            std::cerr << "Error: La respuesta no contiene el campo 'jwt'. Respuesta: " << response << std::endl;
            return "";
        }
    } catch (const std::exception& e) {
        std::cerr << "Error al parsear JSON: " << e.what() << std::endl;
        std::cerr << "Respuesta recibida: " << response << std::endl;
        return "";
    }
}

double consultarTipoCambio(const std::string& token, 
                            const std::string& pais, 
                            const std::string& fecha) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "Error: No se pudo inicializar curl." << std::endl;
        return -1.0;
    }

    std::string response;
    std::string url = "https://api.sebastian.cl/cpyd/v1/exchanges/" + pais + "/" + fecha;

    std::string authHeader = "Authorization: Bearer " + token;

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, authHeader.c_str());
    headers = curl_slist_append(headers, "accept: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        std::cerr << "Error en la consulta de tasa: " << curl_easy_strerror(res) << std::endl;
        return -1.0;
    }

    try {
        json j = json::parse(response);
        if (j.contains("rate")) {
            return j["rate"].get<double>();
        } else {
            std::cerr << "Error: La respuesta no contiene 'rate'. Respuesta: " << response << std::endl;
            return -1.0;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error al parsear JSON de tasa: " << e.what() << std::endl;
        std::cerr << "Respuesta recibida: " << response << std::endl;
        return -1.0;
    }
}