#ifndef _SUP_SERVIDOR_H_
#define _SUP_SERVIDOR_H_

/* *********************************************************
   RENOMEIE ESSE ARQUIVO PARA supservidor.h ANTES DE ALTERAR
   ********************************************************* */

#include "tanques.h"
#include "supdados.h"
#include <string>
#include <list>

#include <thread>
#include "../MySocket/mysocket.h"
/* ACRESCENTAR */

/// A classe que implementa o servidor do sistema de tanques
class SupServidor: public Tanks
{
private:
  // Subclasse privada para representar os usuarios cadastrados no servidor
  struct User
  {
    // Identificacao do usuario
    std::string login;    // Nome de login
    std::string password; // Senha
    bool admin;           // Pode alterar (true) ou soh consultar (false) o sistema
    // Socket de comunicacao

    tcp_mysocket sock;
    /*ACRESCENTAR*/

    // Construtor default
    User(const std::string& Login, const std::string& Senha, bool Admin)
      :login(Login)
      ,password(Senha)
      ,admin(Admin)
      /*ACRESCENTAR*/
    {}
    // Comparacao com string (testa se a string eh igual ao login)
    bool operator==(const std::string& S) const {return login==S;}
    // Usuario estah conectado ou nao?
    inline bool isConnected() const {return sock.connected();/*MODIFICAR*/}
    // Usuario eh administrador ou nao?
    inline bool isAdmin() const {return admin;}
    // Desconecta usuario
    inline void close() {sock.close();/*ACRESCENTAR*/}
  };

public:
  // Construtor default
  SupServidor();
  // Destrutor
  ~SupServidor();

  // Funcoes de consulta
  // Servidor ligado (true) ou desligado (false)
  bool isServerOn() const {return serverOn;}

  // Funcoes de atuacao
  bool setServerOn();                // Liga o servidor: retorna true se OK
  void setServerOff();               // Desliga o servidor

  // Leitura e impressao em console do estado da planta
  void readPrintState() const;
  // Impressao em console dos usuarios do servidor
  void printUsers() const;

  // Funcoes de alteracao da lista de usuarios.
  // Soh podem ser utilizadas quando o servidor nao estah em funcionamento.
  //
  // Adicionar um novo usuario
  bool addUser(const std::string& Login, const std::string& Senha, bool Admin);
  // Remover um usuario
  bool removeUser(const std::string& Login);

private:
  // Construtores e operadores de atribuicao suprimidos (nao existem na classe)
  SupServidor(const SupServidor& other) = delete;
  SupServidor(SupServidor&& other) = delete;
  SupServidor& operator=(const SupServidor& other) = delete;
  SupServidor& operator=(SupServidor&& other) = delete;

  // Estado do servidor como um todo (ligado/desligado)
  bool serverOn;

  // Lista de usuarios do servidor
  std::list<User> LU;
  // Identificador da thread do servidor
  std::thread thr_server;
  /*ACRESCENTAR*/

  // Socket de conexoes
  tcp_mysocket_server sock_server;
  /*ACRESCENTAR*/

  // Leitura do estado dos tanques a partir dos sensores
  void readStateFromSensors(SupState& S) const;
  void atendeCliente(User& U);
  void aceitaConexao(tcp_mysocket& nova);
  // A funcao que implementa a thread do servidor
  // Leitura e envio de dados pelos sockets
  void thr_server_main(void);
};

#endif // _SUP_SERVIDOR_H_
