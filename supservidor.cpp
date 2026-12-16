#include "supservidor.h"
#include <iostream>     /* cerr */
#include <algorithm>
#include <cstdint>      /* uint16_t */

using namespace std;

/// Funcoes auxiliares para imprimir no console os comandos recebidos

/// Funcao para imprimir os comandos CMD_SET_V? e CMD_SET_PUMP
void writeSetParamCmd(uint16_t cmd, uint16_t param, const string& user, bool OK)
{
  switch(cmd)
  {
  case CMD_SET_V1:
    cout << "CMD_SET_V1";
    break;
  case CMD_SET_V2:
    cout << "CMD_SET_V2";
    break;
  case CMD_SET_PUMP:
    cout << "CMD_SET_PUMP";
    break;
  default:
    cout << "UNKNOWN SET PARAM COMMAND\n";
    return;
  }
  cout << ' ' << param << " DE " << user << " ("
       << (OK ? "OK" : "ERROR") << ')' << endl;
}

/// Funcao para imprimir os comandos CMD_LOGIN e CMD_LOGOUT
void writeLogCmd(uint16_t cmd, const string& user, bool OK)
{
  switch(cmd)
  {
  case CMD_LOGIN:
    cout << "CMD_LOGIN";
    break;
  case CMD_LOGOUT:
    cout << "CMD_LOGOUT";
    break;
  default:
    cout << "UNKNOWN LOG COMMAND\n";
    return;
  }
  cout << " DE " << user << " ("
       << (OK ? "OK" : "ERROR") << ')' << endl;
}

/* ========================================
   CLASSE SUPSERVIDOR
   ======================================== */

/// Construtor
SupServidor::SupServidor()
  : Tanks()
  , serverOn(false)
  , LU()

  , thr_server()
  , sock_server()
  /*ACRESCENTAR*/
{
  // Inicializa a biblioteca de sockets
    mysocket_status iResult = mysocket::init();
  /*ACRESCENTAR*/


  // Em caso de erro, mensagem e encerra
  if (iResult != mysocket_status::SOCK_OK)
  {
    cerr <<  "Biblioteca mysocket nao pode ser inicializada";
    exit(-1);
  }
}

/// Destrutor
SupServidor::~SupServidor()
{
  // Deve parar a thread do servidor
  serverOn = false;

  // Fecha todos os sockets dos clientes
  for (auto& U : LU) U.close();
  // Fecha o socket de conexoes
  sock_server.close();
  /*ACRESCENTAR*/

  // Espera o fim da thread do servidor
  if (thr_server.joinable()) thr_server.join();
  /*ACRESCENTAR*/

  // Encerra a biblioteca de sockets
  mysocket::end();
  /*ACRESCENTAR*/
}

/// Liga o servidor
bool SupServidor::setServerOn()
{
  // Se jah estah ligado, nao faz nada
  if (isServerOn()) return true;

  // Liga os tanques
  setTanksOn();

  // Indica que o servidor estah ligado a partir de agora
  serverOn = true;

  try
  {
    // Coloca o socket de conexoes em escuta
    mysocket_status sockStatus = sock_server.listen(SUP_PORT, SOMAXCONN);
    /*ACRESCENTAR*/
    // Em caso de erro, gera excecao
    if (sockStatus != mysocket_status::SOCK_OK /*MODIFICAR*/) throw 1;

    // Lanca a thread do servidor que comunica com os clientes
     thr_server = std::thread([this](){ this->thr_server_main(); });
    /*ACRESCENTAR*/

    // Em caso de erro, gera excecao
    if (!thr_server.joinable()/*MODIFICAR*/) throw 2;
  }
  catch(int i)
  {
    cerr << "Erro " << i << " ao iniciar o servidor\n";

    // Deve parar a thread do servidor
    serverOn = false;

    // Fecha o socket do servidor
     sock_server.close();
    /*ACRESCENTAR*/

    return false;
  }

  // Tudo OK
  return true;
}

/// Desliga o servidor
void SupServidor::setServerOff()
{
  // Se jah estah desligado, nao faz nada
  if (!isServerOn()) return;

  // Deve parar a thread do servidor
  serverOn = false;

  // Fecha todos os sockets dos clientes
  for (auto& U : LU) U.close();
  // Fecha o socket de conexoes
  sock_server.close();
  /*ACRESCENTAR*/

  // Espera pelo fim da thread do servidor
  if (thr_server.joinable()) thr_server.join();
  /*ACRESCENTAR*/

  // Faz o identificador da thread apontar para thread vazia
  thr_server = std::thread();
  /*ACRESCENTAR*/

  // Desliga os tanques
  setTanksOff();
}

/// Leitura do estado dos tanques
void SupServidor::readStateFromSensors(SupState& S) const
{
  // Niveis dos tanques: 0 a 65535
  S.H1 = hTank1();
  S.H2 = hTank2();
  // Entrada da bomba: 0 a 65535
  S.PumpInput = pumpInput();
  // Vazao da bomba: 0 a 65535
  S.PumpFlow = pumpFlow();
  // Estados das valvulas: OPEN, CLOSED
  S.V1 = isV1Open();
  S.V2 = isV2Open();
  // Estah transbordando (true) ou nao (false)
  S.ovfl = isOverflowing();
}

/// Leitura e impressao em console do estado da planta
void SupServidor::readPrintState() const
{
  if (tanksOn())
  {
    SupState S;
    readStateFromSensors(S);
    S.print();
  }
  else
  {
    cout << "Tanques estao desligados!\n";
  }
}

/// Impressao em console dos usuarios do servidor
void SupServidor::printUsers() const
{
  for (const auto& U : LU)
  {
    cout << U.login << '\t'
         << "Admin=" << (U.isAdmin() ? "SIM" : "NAO") << '\t'
         << "Conect=" << (U.isConnected() ? "SIM" : "NAO") << '\n';
  }
}

/// Adicionar um novo usuario
bool SupServidor::addUser(const string& Login, const string& Senha, bool Admin)
{
  // Nao pode ser chamada com servidor em funcionamento
  if (isServerOn())
  {
    cerr << "Nao pode adicionar usuarios com servidor em funcionamento!\n";
    return false;
  }

  // Testa os dados do novo usuario
  if (Login.size()<6 || Login.size()>12) return false;
  if (Senha.size()<6 || Senha.size()>12) return false;

  // Testa se jah existe usuario com mesmo login
  auto itr = find(LU.begin(), LU.end(), Login);
  if (itr != LU.end()) return false;

  // Insere
  LU.push_back( User(Login,Senha,Admin) );

  // Insercao OK
  return true;
}

/// Remover um usuario
bool SupServidor::removeUser(const string& Login)
{
  // Nao pode ser chamada com servidor em funcionamento
  if (isServerOn())
  {
    cerr << "Nao pode remover usuarios com servidor em funcionamento!\n";
    return false;
  }

  // Testa se existe usuario com esse login
  auto itr = find(LU.begin(), LU.end(), Login);
  if (itr == LU.end()) return false;

  // Remove
  LU.erase(itr);

  // Remocao OK
  return true;
}

/// A thread que implementa o servidor.
/// Comunicacao com os clientes atraves dos sockets.
void SupServidor::thr_server_main(void)
{
  // Fila de sockets para aguardar chegada de dados
   mysocket_queue fila;
   uint16_t cmd;
  /*ACRESCENTAR*/

  while (isServerOn())
  {
    // Erros mais graves que encerram o servidor
    // Parametro do throw e do catch eh uma const char* = "texto"
    try
    {
      // Encerra se o socket de conexoes estiver fechado
      if (!sock_server.accepting())
      {
        throw "socket de conexoes fechado";
      }

      // Inclui na fila de sockets todos os sockets que eu
      // quero monitorar para ver se houve chegada de dados

      // Limpa a fila de sockets
      fila.clear();
      /*ACRESCENTAR*/

      // Inclui na fila o socket de conexoes
      fila.include(sock_server);
      /*ACRESCENTAR*/

      // Inclui na fila todos os sockets dos clientes conectados
      for (auto& U : LU)
      {
        if (U.isConnected()) fila.include(U.sock);
      }
      /*ACRESCENTAR*/

      // Espera ateh que chegue dado em algum socket (com timeout)
      mysocket_status iResult = fila.wait_read(SUP_TIMEOUT*1000);
      /*ACRESCENTAR*/

      // De acordo com o resultado da espera:
      switch (iResult)
      {
      // SOCK_TIMEOUT:
      // Saiu por timeout: nao houve atividade em nenhum socket
      case mysocket_status::SOCK_TIMEOUT:
      // Nao faz nada
      break;
      // SOCK_ERROR:
      case mysocket_status::SOCK_ERROR:
      // Erro no select: encerra o servidor
      throw 2;
      break;
      // SOCK_OK:
      // Houve atividade em algum socket da fila:
      case mysocket_status::SOCK_OK:
      //   Testa se houve atividade nos sockets dos clientes. Se sim:

        for (auto iU=LU.begin(); isServerOn() && iU!=LU.end(); ++iU){
          if (isServerOn() && iU->isConnected() && fila.had_activity(iU->sock)){
              //   - Leh o comando
              iResult = iU->sock.read_uint16(cmd);
              switch(cmd){
              //   - Se for um comando de pedido de dados CMD_GET_DATA:
              case CMD_GET_DATA:
              {
              //     - Leh os dados dos tanques
                 SupState S;
                 readStateFromSensors(S);
                 uint16_t resposta[] = {CMD_DATA, S.V1, S.V2, S.H1, S.H2, S.PumpInput, S.PumpFlow, S.ovfl};
                //     - Envia o comando CMD_DATA com os dados
                for (uint16_t v : resposta)
                {
                  if (iU->sock.write_uint16(v) != mysocket_status::SOCK_OK)
                  {
                    iU->close();
                    writeLogCmd(CMD_LOGOUT, iU->login, false);
                    return;
                  }
                }
                break;//   - Se for um comando de atuacao:
              }
              case CMD_SET_V1:
              case CMD_SET_V2:
              case CMD_SET_PUMP:
              {
              // parametros do tanque
                uint16_t param = 0;
                if (iU->sock.read_uint16(param, 1000*SUP_TIMEOUT) != mysocket_status::SOCK_OK)
                {
                  iU->close();
                  writeSetParamCmd(cmd, param, iU->login, false);
                  writeLogCmd(CMD_LOGOUT, iU->login, false);
                  return;
                }

              //     - Executa a acao
                bool autorizado = iU->isAdmin();
                if (autorizado)
                {
                  if (cmd == CMD_SET_V1)       setV1Open(param != 0);
                  else if (cmd == CMD_SET_V2)  setV2Open(param != 0);
                  else                         setPumpInput(param);
                }

                //     - Envia comando com resposta (CMD_OK, CMD_ERROR)
                iU->sock.write_uint16(autorizado ? CMD_OK : CMD_ERROR);
                //     - Imprime em tela o aviso a respeito (writeSetParamCmd)
                writeSetParamCmd(cmd, param, iU->login, autorizado);
              break;
              }
              //   - Se for um comando de logout:
              case CMD_LOGOUT:
              //     - Imprime em tela o aviso a respeito (writeLogCmd)
                writeLogCmd(CMD_LOGOUT, iU->login, true);
              //     - Encerra conexao com o cliente
                iU->close();
              break;
              //   - Se for comando invalido, imprime msg de debug (erro de programacao)
              default:
                cerr << "Comando invalido (" << cmd << ") recebido de " << iU->login << endl;
                //     e encerra cliente
                iU->close();
              break;
              }
            }
            //   Depois, testa se houve atividade no socket de conexao. Se sim:
            if (fila.had_activity(sock_server)){
              //   - Estabelece nova conexao em socket temporario
              tcp_mysocket nova;
              if (sock_server.accept(nova) == mysocket_status::SOCK_OK){
                //   - Leh comando, login e senha
                  std::string login, senha;

                  if (nova.read_uint16(cmd, 1000*SUP_TIMEOUT) != mysocket_status::SOCK_OK || cmd != CMD_LOGIN){
                    nova.write_uint16(CMD_ERROR);
                    nova.close();
                    return;
                  }


                //   - Testa usuario
                  bool leuLogin = (nova.read_string(login, 1000*SUP_TIMEOUT) == mysocket_status::SOCK_OK);
                  bool leuSenha = leuLogin && (nova.read_string(senha, 1000*SUP_TIMEOUT) == mysocket_status::SOCK_OK);


                  if (!leuSenha){
                    nova.write_uint16(CMD_ERROR);
                    nova.close();
                    writeLogCmd(CMD_LOGIN, login, false);
                    return;
                  }

                  auto itr = find(LU.begin(), LU.end(), login);
                  bool valido = (itr != LU.end() && itr->password == senha && !itr->isConnected());

                  //   - Se deu algum erro, envia CMD_ERROR caso haja conexao
                  if (!valido){
                    nova.write_uint16(CMD_ERROR);
                    nova.close();
                    //   - Imprime em tela o aviso a respeito (writeLogCmd)
                    writeLogCmd(CMD_LOGIN, login, false);
                    return;
                  }

                  if (nova.write_uint16(itr->isAdmin() ? CMD_ADMIN_OK : CMD_OK) != mysocket_status::SOCK_OK)
                  {
                    nova.close();
                    writeLogCmd(CMD_LOGIN, login, false);
                    return;
                  }

                  //   - Se deu tudo certo, faz o socket temporario ser o novo socket
                  //     do cliente e envia confirmacao (CMD_ADMIN_OK ou CMD_OK)
                  itr->sock.swap(nova);
                  writeLogCmd(CMD_LOGIN, login, true);

                }

              }
          }

        break;
      }
    } // fim try - Erros mais graves que encerram o servidor
    catch(const char* err)  // Erros mais graves que encerram o servidor
    {
      cerr << "Erro no servidor: " << err << endl;

      // Sai do while e encerra a thread
      serverOn = false;

      // Fecha todos os sockets dos clientes
      for (auto& U : LU) U.close();
      // Fecha o socket de conexoes
      sock_server.close();
      /*ACRESCENTAR*/

      // Os tanques continuam funcionando

    } // fim catch - Erros mais graves que encerram o servidor
  } // fim while (serverOn)
}
