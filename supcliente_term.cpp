#include "supcliente_term.h"
#include <iostream>
#include <cmath>      /* round */

using namespace std;

void SupClienteTerm::main()
{
  // Parametros da conexao com servidor
  string IP,Login,Senha;
  // Variaveis auxiliares para entrada de dados
  int opcao;
  bool opcaoValida;
  uint16_t input_int;  // Entrada de dados inteiros
  double input_double; // Entrada de dados em ponto flutuante
  string input_str;    // Entrada de dados string

  // Imprimir numeros em ponto flutuante sempre com 1 casa decimal
  cout.precision(1);
  cout << fixed;

  do
  {
    // Pode ser que estivesse conectado antes e nao estah mais pq a thread
    // fechou o socket. Entao, eh preciso fazer join na thread.
    if (!isConnected()) join_if_joinable();

    do
    {
      // Escolha da opcao
      opcao = printMenu();

      // Assume inicialmente que a opcao eh valida
      opcaoValida = true;

      // Testa se a opcao eh valida de acordo com o contexto
      if (opcao==0 || opcao==99) continue;
      if (!isConnected())
      {
        if (opcao==1) continue;
      }
      else // Estah conectado
      {
        // Opcoes validas quando estah conectado
        if (opcao==10 || opcao==98) continue;
        // Opcoes validas quando estah conectado como administrador
        if (isAdmin() && opcao>=21 && opcao<=25) continue;
      }
      // Opcao invalida
      opcaoValida = false;
      cout << "Opcao invalida\n";
    }
    while (!opcaoValida); // Repete entrada de dados se opcao invalida

    // Executa a opcao escolhida
    switch(opcao)
    {
    case 0:
      // Soh continua; imprime opcoes na proxima iteracao
      break;
    case 1:
      do
      {
        cout << "IP: ";
        getline(cin,IP);
      }
      while (IP.size() < 7);
      do
      {
        cout << "Login [6-12 caracteres]: ";
        getline(cin,Login);
      }
      while (Login.size()<6 || Login.size()>12);
      do
      {
        cout << "Senha [6-12 caracteres]: ";
        getline(cin,Senha);
      }
      while (Senha.size()<6 || Senha.size()>12);
      // Jah reexibe interface em qualquer caso e exibe msg em caso de erro
      conectar(IP, Login, Senha);  // Lanca a thread
      break;
    case 10:
      do
      {
        cout << "Periodo de amostragem (em s) [10 a 200]: ";
        getline(cin,input_str);
        try
        {
          input_int = stoi(input_str);
        }
        catch(...)
        {
          input_int = 0;
        }
      }
      while (input_int<10 || input_int>200);
      setTimeRefresh(input_int);
      break;
    case 21:
      do
      {
        cout << "Entrada % da bomba [0.0 a 100.0]: ";
        getline(cin,input_str);
        try
        {
          input_double = stof(input_str);
        }
        catch(...)
        {
          input_double = -1.0;
        }
      }
      while (input_double<0.0 || input_double>100.0);
      input_int = round(UINT16_MAX*input_double/100.0);
      // Jah exibe msg em caso de erro
      setPumpInput(input_int);
      break;
    case 22:
      // Jah exibe msg em caso de erro
      setV1Open(true);
      break;
    case 23:
      // Jah exibe msg em caso de erro
      setV2Open(true);
      break;
    case 24:
      // Jah exibe msg em caso de erro
      setV1Open(false);
      break;
    case 25:
      // Jah exibe msg em caso de erro
      setV2Open(false);
      break;
    case 98:
    case 99:
      desconectar(); // Jah faz join na thread
      break;
    default:
      // Opcao inexistente: nao faz nada
      // Nunca deve entrar aqui...
      cerr << "Opcao inexistente!\n";
      break;
    }  // fim switch
  }  // fim do
  while (opcao!=99);
}

/// Imprime menu principal da interface.
/// Retorna opcao escolhida pelo usuario.
int SupClienteTerm::printMenu(void) const
{
  string opcao_str;
  int opcao_int;

  // Impressao das opcoes disponiveis de acordo com o contexto
  cout << "\n=================\n";
  if (!isConnected()) // Cliente nao estah conectado
  {
    cout << "NAO CONECTADO\n";
  }
  else // Cliente estah conectado
  {
    cout << "USUARIO: " << meuUsuario << endl;
  }
  cout << " 0 - Exibir lista de opcoes\n";
  if (!isConnected()) // Cliente nao estah conectado
  {
    cout << " 1 - Conectar cliente ao servidor\n";
    cout << "=================\n";
  }
  else // Cliente estah conectado
  {
    cout << "10 - Alterar o periodo de amostragem dos dados\n";
    if (isAdmin())
    {
      cout << "=================\n";
      cout << "21 - Alterar a entrada da bomba\n";
      cout << "22 - Abrir a valvula do tanque 1\n";
      cout << "23 - Abrir a valvula do tanque 2\n";
      cout << "24 - Fechar a valvula do tanque 1\n";
      cout << "25 - Fechar a valvula do tanque 2\n";
    }
    cout << "=================\n";
    cout << "98 - Desconectar cliente do servidor\n";
  }
  cout << "99 - Sair\n";
  cout << "=================\n";
  cout << "Opcao: ";

  // Leh a opcao desejada pelo usuario
  getline(cin,opcao_str);
  try
  {
    opcao_int = stoi(opcao_str);
  }
  catch(...)
  {
    // Texto invalido (nao conversivel para int)
    opcao_int = -1;
  }
  return opcao_int;
}

/// As funcoes virtuais de exibicao de dados que sao chamadas pela thread.
/// Imprime mensagem de texto no console.

/// Exibe informacao de erro
void SupClienteTerm::virtExibirErro(const std::string& msg) const
{
  cerr << "\n=================\n";
  cerr << msg;
  cerr << "\n=================\n";
}

/// Reexibe a interface
void SupClienteTerm::virtExibirInterface() const
{
  if (!isConnected())
  {
    cout << "\nNAO CONECTADO";
  }
  else
  {
    cout << "\nt=" << timeOn() << " segundos\n";
    lastState().print();
  }
  cout << endl;
}
