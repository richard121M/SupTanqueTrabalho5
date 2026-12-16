#ifndef SUPCLIENTE_QT_H
#define SUPCLIENTE_QT_H

#include <QMainWindow>

#include "supcliente.h"
/* ACRESCENTAR */
#include "suplogin.h"
#include <QLabel>
#include <deque>

QT_BEGIN_NAMESPACE
namespace Ui { class SupClienteQt; }
QT_END_NAMESPACE

/// Numero maximo de pontos a serem exibidos no grafico.
#define NumMaxGraphPoints 181 // Se 1pt cada 20s, entao 0 a 180 = 60min = 1h

class SupClienteQt : public QMainWindow, public SupCliente /* ACRESCENTAR */
{
  Q_OBJECT

public:
  explicit SupClienteQt(QWidget *parent = nullptr);
  ~SupClienteQt();

private:

  // As funcoes virtuais puras de exibicao de dados que sao chamadas pela thread.
  // Para cada cliente, serao implementadas de acordo com a interface em uso.
  // Sao chamadas na thread: nao podem usar funcoes proibidas nesse contexto (soh emitir sinais).
  //
  // Exibe informacao de erro
  void virtExibirErro(const std::string& msg) const override;
  // Redesenha toda a interface (chegada de dados, desconexao, etc)
  void virtExibirInterface() const override;

  // As funcoes virtuais de armazenamento de dados.
  //
  // Armazena o ultimo estado atual da planta
  // Eh chamada na thread: nao pode usar funcoes proibidas nesse contexto.
  void storeState(const SupState& lastS) override;
  // Limpa todos os estados armazenados da planta
  void clearState() override;


signals:
  // Sinaliza a necessidade de exibir informacao de erro
  void signExibirErro(const std::string& msg) const;
  // Sinaliza a necessidade de reexibir a interface do cliente
  void signExibirInterface() const;

private slots:
  void on_actionLogin_triggered();
  void on_actionLogout_triggered();
  void on_actionQuit_triggered();
  void on_buttonV1_clicked(bool open);
  void on_buttonV2_clicked(bool open);
  void on_sliderPump_valueChanged(int value);
  void on_showLevel_toggled(bool checked);
  void on_spinRefresh_valueChanged(int arg1);

  // Conectar ao servidor
  void slotConectar(QString IP, QString Login, QString Senha);

  // Exibe uma janela pop-up com mensagem de erro
  void slotExibirErro(const std::string& msg);
  // Reexibe a interface
  void slotExibirInterface();

// As funcoes privadas da classe
private:
  // Exibir os dados recebidos, se realData eh true,
  // ou tudo 0 (zero), se realData eh false.
  void showData(bool realData=true);

  // Desenha a imagem
  void drawImg();

// As classes privadas da classe
private:
  // Um ponto a ser exibido na imagem, se estiver em modo "graph"
  struct Point
  {
    int t;  // Em segundos
    double h1,h2;
  };

// Os dados privados da classe
private:
  Ui::SupClienteQt *ui;

  // A janela de dialogo de login
  SupLogin *loginWindow;

  // O texto da barra de status
  QLabel *statusMsg;

  // Exibe o nivel atual dos tanques (true) ou o grafico (false)
  bool displayLevel;

  // O periodo medio entre recebimento de dados
  int meanDeltaT;

  // Os pontos a serem exibidos na imagem, se estiver em modo "graph"
  std::deque<Point> points;

  // A imagem do icone de advertencia do transbordamento
  QPixmap alert;

  // A imagem a ser exibida
  QPixmap img;

  // Quando o objeto for redimensionado
  void resizeEvent(QResizeEvent *event) override;
};
#endif // SUPCLIENTE_QT_H
