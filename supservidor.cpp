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

 // , thr_serve()
 // , sock_server()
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
    /*ACRESCENTAR*/
    // Em caso de erro, gera excecao
    if (/*MODIFICAR*/true) throw 1;

    // Lanca a thread do servidor que comunica com os clientes
    /*ACRESCENTAR*/
    // Em caso de erro, gera excecao
    if (/*MODIFICAR*/true) throw 2;
  }
  catch(int i)
  {
    cerr << "Erro " << i << " ao iniciar o servidor\n";

    // Deve parar a thread do servidor
    serverOn = false;

    // Fecha o socket do servidor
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
  /*ACRESCENTAR*/

  while (isServerOn())
  {
    // Erros mais graves que encerram o servidor
    // Parametro do throw e do catch eh uma const char* = "texto"
    try
    {
      // Encerra se o socket de conexoes estiver fechado
      if (/*MODIFICAR*/true)
      {
        throw "socket de conexoes fechado";
      }

      // Inclui na fila de sockets todos os sockets que eu
      // quero monitorar para ver se houve chegada de dados

      // Limpa a fila de sockets
      /*ACRESCENTAR*/
      // Inclui na fila o socket de conexoes
      /*ACRESCENTAR*/
      // Inclui na fila todos os sockets dos clientes conectados
      /*ACRESCENTAR*/

      // Espera ateh que chegue dado em algum socket (com timeout)
      /*ACRESCENTAR*/

      // De acordo com o resultado da espera:
      // SOCK_TIMEOUT:
      // Saiu por timeout: nao houve atividade em nenhum socket
      // Nao faz nada
      // SOCK_ERROR:
      // Erro no select: encerra o servidor
      // SOCK_OK:
      // Houve atividade em algum socket da fila:
      //   Testa se houve atividade nos sockets dos clientes. Se sim:
      //   - Leh o comando
      //   - Se for um comando de pedido de dados CMD_GET_DATA:
      //     - Leh os dados dos tanques
      //     - Envia o comando CMD_DATA com os dados
      //   - Se for um comando de atuacao:
      //     - Executa a acao
      //     - Envia comando com resposta (CMD_OK, CMD_ERROR)
      //     - Imprime em tela o aviso a respeito (writeSetParamCmd)
      //   - Se for um comando de logout:
      //     - Imprime em tela o aviso a respeito (writeLogCmd)
      //     - Encerra conexao com o cliente
      //   - Se for comando invalido, imprime msg de debug (erro de programacao)
      //     e encerra cliente
      //   Depois, testa se houve atividade no socket de conexao. Se sim:
      //   - Estabelece nova conexao em socket temporario
      //   - Leh comando, login e senha
      //   - Testa usuario
      //   - Se deu tudo certo, faz o socket temporario ser o novo socket
      //     do cliente e envia confirmacao (CMD_ADMIN_OK ou CMD_OK)
      //   - Se deu algum erro, envia CMD_ERROR caso haja conexao
      //   - Imprime em tela o aviso a respeito (writeLogCmd)

    } // fim try - Erros mais graves que encerram o servidor
    catch(const char* err)  // Erros mais graves que encerram o servidor
    {
      cerr << "Erro no servidor: " << err << endl;

      // Sai do while e encerra a thread
      serverOn = false;

      // Fecha todos os sockets dos clientes
      for (auto& U : LU) U.close();
      // Fecha o socket de conexoes
      /*ACRESCENTAR*/

      // Os tanques continuam funcionando

    } // fim catch - Erros mais graves que encerram o servidor
  } // fim while (serverOn)
}



