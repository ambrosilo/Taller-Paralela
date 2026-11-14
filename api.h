#ifndef API_H
#define API_H

#include <string>


std::string obtenerTokenJWT();


double consultarTipoCambio(const std::string& token, 
                            const std::string& pais, 
                            const std::string& fecha);

#endif