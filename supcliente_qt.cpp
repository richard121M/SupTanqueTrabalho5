#include <QPen>
#include <QPainter>
#include <QFont>
#include <QPolygonF>
#include <QResizeEvent>
#include <QMessageBox>
#include <cmath>            // pow, round
#include "tanques-param.h"
#include "supcliente_qt.h"
#include "ui_supcliente_qt.h"

// Arredonda um numero para N casas decimais apos o ponto
static double roundN(double val, int N)
{
  double potencia = std::pow(10.0, N);
  return std::round(potencia*val)/potencia;
}

SupClienteQt::SupClienteQt(QWidget *parent)
  : QMainWindow(parent)
  , SupCliente()
  /* ACRESCENTAR */
  , ui(new Ui::SupClienteQt)
  , loginWindow(new SupLogin(this))
  , statusMsg(new QLabel(this))
  , displayLevel(true)
  , meanDeltaT(10)
  , points()
  , alert()
  , img()
{
  ui->setupUi(this);

  // Os titulos das secoes do supervisorio
  ui->labelActuators->setStyleSheet("background-color: white");
  ui->labelSensors->setStyleSheet("background-color: white");
  ui->labelVisualization->setStyleSheet("background-color: white");

  // Os botoes push botton das valvulas

  // Sao checaveis (alternam on/off)
  ui->buttonV1->setCheckable(true);
  ui->buttonV2->setCheckable(true);
  // Valvula fechada (nao checado) - cinza esverdeado, valvula aberta (checado) - cinza avermelhado
  ui->buttonV1->setStyleSheet("QPushButton {background-color: #F0FFF0;"
                              "border-style: outset;"
                              "border-width: 2px;"
                              "padding: 3px}"
                              "QPushButton:checked { background-color: #FFF0F0;"
                              "border-style: inset;"
                              "border-width: 2px;"
                              "padding: 3px}");
  ui->buttonV2->setStyleSheet("QPushButton {background-color: #F0FFF0;"
                              "border-style: outset;"
                              "border-width: 2px;"
                              "padding: 3px}"
                              "QPushButton:checked { background-color: #FFF0F0;"
                              "border-style: inset;"
                              "border-width: 2px;"
                              "padding: 3px}");

  // O slider da bomba

  ui->sliderPump->setMinimum(0);
  ui->sliderPump->setMaximum(65535);
  ui->sliderPump->setPageStep(1000);
  // Soh gera um unico sinal valueChanged ao final do movimento do slider
  ui->sliderPump->setTracking(false);

  // Os displays LCD

  // Cor de fundo branco
  qApp->setStyleSheet("QLCDNumber { background-color: white }");
  // Paleta de cores para todos os displays (exceto overflow)
  auto paleta = ui->lcdH1Cm->palette();
  paleta.setColor(paleta.WindowText, Qt::red);
  // Numeros nao ressaltados (flat), 5 digitos, ponto ocupa um digito, paleta letra vermelha
  // H1
  ui->lcdH1Cm->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdH1Cm->setDigitCount(5);
  ui->lcdH1Cm->setSmallDecimalPoint(false);
  ui->lcdH1Cm->setPalette(paleta);
  ui->lcdH1Perc->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdH1Perc->setDigitCount(5);
  ui->lcdH1Perc->setSmallDecimalPoint(false);
  ui->lcdH1Perc->setPalette(paleta);
  // H2
  ui->lcdH2Cm->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdH2Cm->setDigitCount(5);
  ui->lcdH2Cm->setSmallDecimalPoint(false);
  ui->lcdH2Cm->setPalette(paleta);
  ui->lcdH2Perc->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdH2Perc->setDigitCount(5);
  ui->lcdH2Perc->setSmallDecimalPoint(false);
  ui->lcdH2Perc->setPalette(paleta);
  // Bomba
  ui->lcdPumpVal->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdPumpVal->setDigitCount(5);
  ui->lcdPumpVal->setSmallDecimalPoint(false);
  ui->lcdPumpVal->setPalette(paleta);
  ui->lcdPumpPerc->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdPumpPerc->setDigitCount(5);
  ui->lcdPumpPerc->setSmallDecimalPoint(false);
  ui->lcdPumpPerc->setPalette(paleta);
  // Vazao
  ui->lcdFlowLMin->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdFlowLMin->setDigitCount(5);
  ui->lcdFlowLMin->setSmallDecimalPoint(false);
  ui->lcdFlowLMin->setPalette(paleta);
  ui->lcdFlowPerc->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdFlowPerc->setDigitCount(5);
  ui->lcdFlowPerc->setSmallDecimalPoint(false);
  ui->lcdFlowPerc->setPalette(paleta);
  // overflow
  // Fundo vermelho, numeros nao ressaltados (flat), 5 digitos, paleta letra branca,
  // conteudo texto (nao numeros), widget normalmente oculto
  ui->lcdOverflow->setStyleSheet("background-color: red");
  ui->lcdOverflow->setSegmentStyle(QLCDNumber::Flat);
  ui->lcdOverflow->setDigitCount(5);
  paleta.setColor(paleta.WindowText, Qt::white);
  ui->lcdOverflow->setPalette(paleta);
  ui->lcdOverflow->display("O-FLO");

  // A barra de status
  statusBar()->addWidget(statusMsg);

  // A conexao dos sinais e slots

  // Os sinais da SupClienteQt
  connect(this, &SupClienteQt::signExibirErro,
          this, &SupClienteQt::slotExibirErro);
  connect(this, &SupClienteQt::signExibirInterface,
          this, &SupClienteQt::slotExibirInterface);

  // Os sinais da SupLogin
  connect(loginWindow, &SupLogin::signConectar,
          this, &SupClienteQt::slotConectar);

  // O icone da aplicacao
  QPixmap pixIcon;
  if (pixIcon.load("scada_icon.png","PNG"))
  {
    setWindowIcon(QIcon(pixIcon));
  }
  else if (pixIcon.load("..\\SupTanques\\scada_icon.png","PNG"))
  {
    setWindowIcon(QIcon(pixIcon));
  }

  // A imagem de alerta de transbordamento
  alert = QPixmap(61,53);
  alert.fill(QColor(0,255,255,0));  // Fundo ciano transparente

  // Os elementos para desenho
  QPen pen;
  QPainter painter;
  QPolygon poly;

  painter.begin(&alert);
  painter.setRenderHint(QPainter::Antialiasing);

  // Linhas arredondadas
  pen.setCapStyle(Qt::RoundCap);
  pen.setJoinStyle(Qt::RoundJoin);

  // O triangulo
  pen.setColor(Qt::black);
  pen.setWidth(4);
  painter.setPen(pen);
  painter.setBrush(Qt::yellow);
  poly.setPoints(3, 2,50 , 58,50 , 30,2);
  painter.drawPolygon(poly);

  // A barra do ponto de exclamacao
  pen.setCapStyle(Qt::RoundCap);
  pen.setJoinStyle(Qt::RoundJoin);
  pen.setWidth(3);
  painter.setPen(pen);
  painter.setBrush(Qt::black);
  poly.setPoints(4, 30,35 , 33,20 , 30,17, 27,20);
  painter.drawConvexPolygon(poly);
  // O circulo do ponto de exclamacao
  painter.drawEllipse(QPoint(30,42), 3,3);

  painter.end();

  // Exibe a interface
  slotExibirInterface();
}

SupClienteQt::~SupClienteQt()
{
  delete ui;
}

/// As funcoes virtuais que sao chamadas pela thread e tambem pelo programa principal.
/// Como podem ser chamadas pela thread, nao podem alterar diretamente a interface.
/// Devem emitir sinais que serao processados no programa principal.


/// Exibe informacao de erro
void SupClienteQt::virtExibirErro(const std::string& msg) const
{
  emit signExibirErro(msg);
}

/// Reexibe interface
void SupClienteQt::virtExibirInterface() const
{
  emit signExibirInterface();
}

/// As funcoes virtuais de armazenamento de dados.
/// Precisam complementar as funcoes existentes na classe base,
/// para acrescentar o armazenamento no historico de dados para o grafico.
/// Como podem ser chamadas pela thread, nao podem alterar diretamente a interface.

/// Armazena o ultimo estado atual da planta
void SupClienteQt::storeState(const SupState& S)
{
  // Chama a funcao da classe base
  SupCliente::storeState(S);

  // Calcula o ponto do grafico que corresponde ao ultimo estado da planta
  Point P;
  P.t = timeOn();
  P.h1 = MaxTankLevelMeasurement*S.H1/UINT16_MAX;
  P.h2 = MaxTankLevelMeasurement*S.H2/UINT16_MAX;

  // Recalcula o intervalo medio de tempo entre chegadas de dados
  if (!points.empty())
  {
    int lastDeltaT = P.t - points.back().t;
    if (points.size()>1) meanDeltaT = (2*meanDeltaT + lastDeltaT)/3;
    else meanDeltaT= lastDeltaT;
  }

  // Insere o novo ponto no grafico
  points.push_back(P);
  if (points.size() > NumMaxGraphPoints) points.pop_front();
}

/// Limpa todos os estados armazenados da planta
void SupClienteQt::clearState()
{
  // Chama a funcao da classe base
  SupCliente::clearState();
  // Limpa os pontos do grafico
  points.clear();
}


void SupClienteQt::on_actionLogin_triggered()
{
  loginWindow->clear();
  loginWindow->show();
}

void SupClienteQt::on_actionLogout_triggered()
{
  // Desconecta caso esteja conectado
  // Esta funcao jah testa se estah conectado ou nao
  // e redesenha toda a interface.
  desconectar();
  /* ACRESCENTAR */
}

void SupClienteQt::on_actionQuit_triggered()
{
  // Desconecta caso esteja conectado.
  // Esta funcao jah testa se estah conectado ou nao
  // e redesenha toda a interface.
  desconectar();
  /* ACRESCENTAR */
  // Encerra a janela
  QCoreApplication::quit();
}

void SupClienteQt::on_buttonV1_clicked(bool open)
{
  // Chama funcao que altera estado da valvula 1.
  // Jah exibe msg de erro em caso de insucesso.
  setV1Open(open);
  /* ACRESCENTAR */
}

void SupClienteQt::on_buttonV2_clicked(bool open)
{
  // Chama funcao que altera estado da valvula 2.
  // Jah exibe msg de erro em caso de insucesso.
  setV2Open(open);
  /* ACRESCENTAR */
}

void SupClienteQt::on_sliderPump_valueChanged(int value)
{
  // Chama funcao que altera entrada da bomba.
  // Jah exibe msg de erro em caso de insucesso.
   setPumpInput(value);
  /* ACRESCENTAR */

  // Exibe valores nos displays LCD
  ui->lcdPumpVal->display(value);
  double PumpPerc = roundN( (100.0*value)/UINT16_MAX, 2 );
  ui->lcdPumpPerc->display(PumpPerc);
}

void SupClienteQt::on_showLevel_toggled(bool checked)
{
  if (displayLevel != checked)
  {
    displayLevel = checked;

    // Redesenha a imagem
    drawImg();
  }
}

void SupClienteQt::on_spinRefresh_valueChanged(int arg1)
{
  // Altera o intervalo entre solicitacoes de dados
  setTimeRefresh(arg1);
  /* ACRESCENTAR */
}

/// Conectar ao servidor
void SupClienteQt::slotConectar(QString IP, QString Login, QString Senha)
{
  // Chama funcao que conecta com o servidor.
  // Jah reexibe interface em qualquer caso e exibe msg em caso de erro.
  conectar(IP.toStdString(), Login.toStdString(), Senha.toStdString());
  /* ACRESCENTAR */
}

/// Exibir informacao de erro
void SupClienteQt::slotExibirErro(const std::string& msg)
{
  QMessageBox::critical(this, "SupTanques error", QString::fromStdString(msg));
}

void SupClienteQt::slotExibirInterface()
{
  // Guarda o estado do cliente na ultima vez que foi chamada essa funcao:
  //   =0 se eh a primeira vez que a funcao eh chamada;
  //   >0 se estava conectado;
  //   <0 se estava desconectado;
  // Se, na chamada atual, o estado for o mesmo que na chamada anterior,
  // entao algumas acoes nao precisam ser reexecutadas, tais como
  // habilitar ou desabilitar os widgets.
  static int estavaConectado=0;

  // Booleano que indica se cliente estah conectado ou nao.
  // Chama funcao que retorna essa informacao.
  bool estahConectado = isConnected();
  // Booleano que indica se cliente eh administrador ou nao.
  // Chama funcao que retorna essa informacao.
  bool ehAdministrador = isAdmin();

  // Redesenha toda a interface.
  // O redesenho eh diferente caso o cliente esteja conectado ou nao.
  if (estahConectado)
  {
    // Testa se nao estava conectado na execucao anterior
    if (estavaConectado <=0)
    {
      // Memoriza que estah conectado;
      estavaConectado = 1;

      // Desabilita opcao conectar
      ui->actionLogin->setEnabled(false);
      // Habilita opcao desconectar
      ui->actionLogout->setEnabled(true);

      // Habilita atuadores na planta, se for administrador
      if (ehAdministrador)
      {
        // Os botoes push botton
        ui->buttonV1->setEnabled(true);
        ui->buttonV2->setEnabled(true);
        // O slider da bomba
        ui->sliderPump->setEnabled(true);
      }

      // Habilita os botoes para escolher o modo de visualizacao
      ui->showLevel->setChecked(true);
      ui->showLevel->setEnabled(true);
      ui->showGraph->setEnabled(true);

      // Habilita o spin para escolher o periodo de visualizacao
      ui->spinRefresh->setEnabled(true);

      // Barra de status
      // Texto da mensagem varia se for administrador ou nao
      QString msg = QString(" CONNECTED: ") + QString::fromStdString(meuUsuario) +
          " (" + (ehAdministrador ? "admin" : "viewer") + ")";
      statusMsg->setText(msg);
    }

    // Exibe nos visualizadores o ultimo estado lido da planta.
    showData();

    // Exibe a imagem
    drawImg();
  }
  else // Nao estah conectada
  {
    // Testa se nao estava desconectado na execucao anterior
    if (estavaConectado >=0)
    {
      // Memoriza que estah desconectado;
      estavaConectado = -1;

      // Habilita opcao conectar
      ui->actionLogin->setEnabled(true);
      // Desabilita opcao desconectar
      ui->actionLogout->setEnabled(false);

      // Limpa os visualizadores.
      // Feito feito antes de desabilitar os widgets.
      showData(false);

      // Desabilita atuadores na planta
      // Os botoes push botton
      ui->buttonV1->setEnabled(false);
      ui->buttonV2->setEnabled(false);
      // O slider da bomba
      ui->sliderPump->setEnabled(false);

      // Esconde mostrador de overflow
      ui->lcdOverflow->hide();

      // Desabilita os botoes para escolher o modo de visualizacao
      ui->showLevel->setChecked(true);
      ui->showLevel->setEnabled(false);
      ui->showGraph->setEnabled(false);

      // Desabilita o spin para escolher o periodo de visualizacao
      ui->spinRefresh->setEnabled(false);

      // A barra de status
      statusMsg->setText(" DISCONNECTED");

      // Limpa a imagem
      ui->image->clear();
    }
  }
}

void SupClienteQt::showData(bool realData)
{
  // O estado das valvulas que deve ser exibido:
  // o valor correspondente no ultimo estado (realData true) ou 0 (realData false)
  uint16_t V1 = (realData ?  lastState().V1 : 0);
  uint16_t V2 = (realData ? lastState().V2 : 0);
  // As alturas dos tanques que devem ser exibidas
  uint16_t H1 = (realData ? lastState().H1 : 0);
  uint16_t H2 = (realData ? lastState().H2 : 0);
  // O alarme de transbordamento que deve ser exibido
  uint16_t OverFlow = (realData ? lastState().ovfl : 0);
  // A entrada da bomba que deve ser exibida
  uint16_t PInput = (realData ? lastState().PumpInput : 0);
  // O fluxo da bomba que deve ser exibido
  uint16_t Flow = (realData ? lastState().PumpFlow : 0);

  // Altera os push buttom das valvulas.
  // Como vai alterar o estado do pushButtom com setChecked, precisa anter bloquear a geracao de sinais.
  // Senao, vai executar on_buttonV?_clicked, chamar setValve e enviar um comando para o servidor.
  //
  // V1
  ui->buttonV1->blockSignals(true);
  if (V1 != 0)
  {
    // Valvula aberta
    ui->buttonV1->setChecked(true);
    ui->buttonV1->setText("OPEN");
  }
  else
  {
    // Valvula fechada
    ui->buttonV1->setChecked(false);
    ui->buttonV1->setText("CLOSED");
  }
  ui->buttonV1->blockSignals(false);
  //
  // V2
  ui->buttonV2->blockSignals(true);
  if (V2 != 0)
  {
    // Valvula aberta
    ui->buttonV2->setChecked(true);
    ui->buttonV2->setText("OPEN");
  }
  else
  {
    // Valvula fechada
    ui->buttonV2->setChecked(false);
    ui->buttonV2->setText("CLOSED");
  }
  ui->buttonV2->blockSignals(false);

  // Exibe valores da altura dos tanques nos displays LCD
  // H1
  double H1Perc = roundN( (100.0*H1)/UINT16_MAX, 2 );
  ui->lcdH1Perc->display(H1Perc);
  double H1Cm = roundN( MaxTankLevelMeasurement*H1Perc, 2 );
  ui->lcdH1Cm->display(H1Cm);
  // H2
  double H2Perc = roundN( (100.0*H2)/UINT16_MAX, 2 );
  ui->lcdH2Perc->display(H2Perc);
  double H2Cm = roundN( MaxTankLevelMeasurement*H2Perc, 2 );
  ui->lcdH2Cm->display(H2Cm);
  // Exibe overflow
  if (OverFlow != 0) ui->lcdOverflow->show(); // Estah transbordando
  else ui->lcdOverflow->hide();               // Nao estah transbordando

  // Altera o valor do slider da entrada da bomba.
  // Como vai alterar o estado do slider com setValue, precisa anter bloquear a geracao de sinais.
  // Senao, vai executar on_sliderPump_valueChanged e enviar um comando para o servidor.
  ui->sliderPump->blockSignals(true);
  ui->sliderPump->setValue(PInput);
  ui->sliderPump->blockSignals(false);

  // Exibe valores da entrada da bomba nos displays LCD
  ui->lcdPumpVal->display(PInput);
  double PumpPerc = roundN( (100.0*PInput)/UINT16_MAX, 2 );
  ui->lcdPumpPerc->display(PumpPerc);

  // Exibe valores fluxo da bomba nos displays LCD
  double FlowPerc = roundN( (100.0*Flow)/UINT16_MAX, 2 );
  ui->lcdFlowPerc->display(FlowPerc);
  double FlowLMin = roundN( 600.0*MaxPumpFlowMeasurement*FlowPerc, 3 );
  ui->lcdFlowLMin->display(FlowLMin);
}

void SupClienteQt::drawImg()
{
  // As dimensoes do QLabel onde exibe a imagem (pixels)
  int labelWidthPx=ui->image->width(), labelHeightPx=ui->image->height();

  if (points.empty())
  {
    img = QPixmap(labelWidthPx,labelHeightPx);
    img.fill(Qt::white);
    ui->image->setPixmap(img);
    return;
  }

  // Os limites no eixo horizontal (X) e vertical (Y), em unidades fisicas
  double minX, maxX;
  double /*minY=0.0,*/ maxY;

  // As dimensoes da imagem (pixels)
  int imgWidthPx, imgHeightPx;
  // A margem da imagem (pixels)
  const int imgMarginPx = 50;
  // O tamanho da fonte (pixels)
  const int fontSizePx = imgMarginPx/2;

  if (displayLevel)
  {
    //
    // DIMENSIONA IMAGEM PARA OS TANQUES
    //

    // Limites do desenho
    minX = 0.0;
    maxX = Tank1Width + Tank2Width;
    maxY = TankHeight;
    // Dimensoes da imagem
    if ((labelWidthPx-2*imgMarginPx)/maxX >= (labelHeightPx-2*imgMarginPx)/maxY)
    {
      // O QLabel eh mais largo que alto
      imgHeightPx = labelHeightPx;
      imgWidthPx = std::round((imgHeightPx-2*imgMarginPx)*(maxX/maxY) + 2*imgMarginPx);
    }
    else
    {
      // O QLabel eh mais alto que largo
      imgWidthPx = labelWidthPx;
      imgHeightPx = std::round((imgWidthPx-2*imgMarginPx)*(maxY/maxX) + 2*imgMarginPx);
    }
  }
  else
  {
    //
    // DIMENSIONA IMAGEM PARA O GRAFICO
    //

    // Limites do desenho.
    // Nao precisa testar se points.empty(), pois essa condicao jah eh testada antes
    // e encerra a funcao caso seja verdadeira.
    minX = points.front().t;
    if (points.size() < NumMaxGraphPoints)
    {
      maxX = points.back().t + (NumMaxGraphPoints-points.size())*meanDeltaT;
    }
    else
    {
      maxX = points.back().t;
    }
    maxY = MaxTankLevelMeasurement;
    // Dimensoes da imagem
    imgWidthPx = labelWidthPx;
    imgHeightPx = labelHeightPx;
  }

  // A funcao que converte de X para coordenada horizontal
  auto convX = [&](double X) -> double
  {
    return imgMarginPx + ((X-minX)/(maxX-minX))*(imgWidthPx-1 - 2*imgMarginPx);
  };
  // A funcao que converte de deltaX para delta coordenada horizontal
  auto convDeltaX = [&](double DX) -> double
  {
    return (DX/(maxX-minX))*(imgWidthPx-1 - 2*imgMarginPx);
  };
  // A funcao que converte de Y para coordenada vertical
  auto convY = [&](double Y) -> double
  {
    return imgHeightPx-1-imgMarginPx - (Y/maxY)*(imgHeightPx-1 - 2*imgMarginPx);
  };
  // A funcao que converte de deltaY para delta coordenada vertical
  auto convDeltaY = [&](double DY) -> double
  {
    return (DY/maxY)*(imgHeightPx-1 - 2*imgMarginPx);
  };

  // Cria e preenche a imagem
  img = QPixmap(imgWidthPx,imgHeightPx);
  img.fill(Qt::white);

  // Os elementos para desenho
  QPen pen;
  QPainter painter;

  // Inicia o desenho na imagem
  painter.begin(&img);

  if (displayLevel)
  {
    //
    // DESENHA OS TANQUES
    //

    // Os fluidos (conteudo dos tanques)
    // Nao precisa testar se points.empty(), pois essa condicao jah eh testada antes e encerra a funcao
    Point P = points.back();
    pen.setWidth(0);
    pen.setColor(Qt::cyan);
    painter.setPen(pen);
    painter.fillRect(convX(0.0),convY(P.h1),
                     convDeltaX(Tank1Width),convDeltaY(P.h1),Qt::cyan);
    painter.fillRect(convX(Tank1Width),convY(P.h2),
                     convDeltaX(Tank2Width),convDeltaY(P.h2),Qt::cyan);

    // As paredes dos tanques
    pen.setWidth(3);
    pen.setColor(Qt::black);
    painter.setPen(pen);
    // Tanque 1
    painter.drawLine(QLineF(convX(0.0),convY(0.0),
                            convX(0.0),convY(TankHeight)));
    painter.drawLine(QLineF(convX(0.0),convY(0.0),
                            convX(Tank1Width),convY(0.0)));
    painter.drawLine(QLineF(convX(Tank1Width),convY(0.0),
                            convX(Tank1Width),convY(TankHeight)));
    // Tanque 2
    painter.drawLine(QLineF(convX(Tank1Width),convY(0.0),
                            convX(Tank1Width+Tank2Width),convY(0.0)));
    painter.drawLine(QLineF(convX(Tank1Width+Tank2Width),convY(0.0),
                            convX(Tank1Width+Tank2Width),convY(TankHeight)));

    // As aberturas: orificios e valvulas
    pen.setWidth(3);
    // O triangulo para desenhar os escoamentos pelos orificios
    QPolygonF triangle(3);
    // A dimensao das aberturas (pixels)
    const int holePx = 20;
    // O orificio entre os tanques
    if ( (convY(P.h1)<=convY(Hole12Height)-holePx &&
         convY(P.h2)<=convY(Hole12Height)-holePx) )
    {
      // Os dois niveis estao acima da borda superior do orificio
      pen.setColor(Qt::cyan);
      painter.setPen(pen);
    }
    else if ( (P.h1<=Hole12Height &&
              P.h2<=Hole12Height) )
    {
      // Os dois niveis estao abaixo da borda inferior do orificio
      pen.setColor(Qt::white);
      painter.setPen(pen);
    }
    else
    {
      // Um nivel acima e outro abaixo do orificio
      pen.setColor(Qt::cyan);
      painter.setPen(pen);
      painter.setBrush(Qt::cyan);

      double ySup,yInf;
      if (P.h1>P.h2)
      {
        // Escoamento de T1 para T2
        ySup = std::max(convY(P.h1), convY(Hole12Height)-holePx);
        yInf = std::min(convY(P.h2), convY(Hole12Height));
        triangle[0] = QPointF(convX(Tank1Width)+holePx,yInf);
      }
      else
      {
        // Escoamento de T2 para T1
        ySup = std::max(convY(P.h2), convY(Hole12Height)-holePx);
        yInf = std::min(convY(P.h1), convY(Hole12Height));
        triangle[0] = QPointF(convX(Tank1Width)-holePx, yInf);
      }
      triangle[1] = QPointF(convX(Tank1Width), yInf);
      triangle[2] = QPointF(convX(Tank1Width), ySup);
      painter.drawPolygon(triangle);
    }
    painter.drawLine(QLineF(convX(Tank1Width), convY(Hole12Height),
                            convX(Tank1Width), convY(Hole12Height)-holePx));
    // O orificio de transbordamento
    if (P.h1>OverflowHeight)
    {
      pen.setColor(Qt::cyan);
      painter.setPen(pen);
      painter.setBrush(Qt::cyan);
      triangle[0] = QPointF(convX(0.0)-holePx, convY(OverflowHeight));
      triangle[1] = QPointF(convX(0.0), convY(OverflowHeight));
      triangle[2] = QPointF(convX(0.0), std::max(convY(P.h1),convY(OverflowHeight)-holePx));
      painter.drawPolygon(triangle);
    }
    else
    {
      pen.setColor(Qt::white);
      painter.setPen(pen);
    }
    painter.drawLine(QLineF(convX(0.0), convY(OverflowHeight),
                            convX(0.0), convY(OverflowHeight)-holePx));
    // Testa se estah transbordando, usando a funcao de consulta do ultimo estado
    if (overflow())
    {
      // Desenha o icone de advertencia de transbordamento
      painter.drawPixmap(convX(0.0)+imgMarginPx/2, convY(OverflowHeight), alert);
    }
    // Testa se a valvula 1 estah aberta, usando a funcao de consulta do ultimo estado
    if (v1Open())
    {
      if (P.h1>0.0)
      {
        pen.setColor(Qt::cyan);
        painter.setPen(pen);
        painter.setBrush(Qt::cyan);
        triangle[0] = QPointF(convX(Tank1Width/2.0)-holePx/2.0, convY(0.0));
        triangle[1] = QPointF(convX(Tank1Width/2.0)+holePx/2.0, convY(0.0));
        triangle[2] = QPointF(convX(Tank1Width/2.0), convY(0.0)+holePx);
        painter.drawPolygon(triangle);
      }
      else
      {
        pen.setColor(Qt::white);
        painter.setPen(pen);
      }
      painter.drawLine(QLineF(convX(Tank1Width/2.0)-holePx/2.0, convY(0.0),
                              convX(Tank1Width/2.0)+holePx/2.0, convY(0.0)));
    }
    // Testa se a valvula 2 estah aberta, usando a funcao de consulta do ultimo estado
    if (v2Open())
    {
      if (P.h2>0.0)
      {
        pen.setColor(Qt::cyan);
        painter.setPen(pen);
        painter.setBrush(Qt::cyan);
        triangle[0] = QPointF(convX(Tank1Width+Tank2Width/2.0)-holePx/2.0, convY(0.0));
        triangle[1] = QPointF(convX(Tank1Width+Tank2Width/2.0)+holePx/2.0, convY(0.0));
        triangle[2] = QPointF(convX(Tank1Width+Tank2Width/2.0), convY(0.0)+holePx);
        painter.drawPolygon(triangle);
      }
      else
      {
        pen.setColor(Qt::white);
        painter.setPen(pen);
      }
      painter.drawLine(QLineF(convX(Tank1Width+Tank2Width/2.0)-holePx/2.0, convY(0.0),
                              convX(Tank1Width+Tank2Width/2.0)+holePx/2.0, convY(0.0)));
    }

    // Os titulos dos tanques
    QFont font = painter.font();
    font.setPixelSize(fontSizePx);
    painter.setFont(font);
    pen.setWidth(1);
    pen.setColor(Qt::black);
    painter.setPen(pen);
    // Tanque 1
    painter.drawText(QRectF(convX(0.0),convY(TankHeight)-imgMarginPx,
                            convDeltaX(Tank1Width), imgMarginPx),
                     Qt::AlignCenter,
                     "Tank 1");
    // Tanque 2
    painter.drawText(QRectF(convX(Tank1Width),convY(TankHeight)-imgMarginPx,
                            convDeltaX(Tank2Width), imgMarginPx),
                     Qt::AlignCenter,
                     "Tank 2");
  }
  else
  {
    //
    // DESENHA O GRAFICO
    //

    // Os eixos
    pen.setWidth(2);
    pen.setColor(Qt::black);
    painter.setPen(pen);
    // Eixo horixontal
    painter.drawLine(QLineF(convX(minX),convY(0.0),
                            convX(maxX),convY(0.0)));
    // Eixo vertical
    painter.drawLine(QLineF(convX(minX),convY(0.0),
                            convX(minX),convY(maxY)));

    // A indicacao das alturas dos orificios (linha tracejada no grafico)
    pen.setStyle(Qt::DashLine);
    pen.setWidth(1);
    painter.setPen(pen);
    // O orificio entre os tanques
    painter.drawLine(QLineF(convX(minX),convY(Hole12Height),
                            convX(maxX),convY(Hole12Height)));
    // O orificio de transbordamento
    painter.drawLine(QLineF(convX(minX),convY(OverflowHeight),
                            convX(maxX),convY(OverflowHeight)));

    // As curvas dos niveis dos tanques
    pen.setStyle(Qt::SolidLine);
    pen.setWidth(1);
    if (points.size() > 1)
    {
      // O nivel H1
      pen.setColor(Qt::blue);
      painter.setPen(pen);
      for (unsigned i=1; i<points.size(); ++i)
      {
        painter.drawLine(QLineF(convX(points[i-1].t),convY(points[i-1].h1),
                                convX(points[i].t),convY(points[i].h1)));
      }

      // O nivel H2
      pen.setColor(Qt::red);
      painter.setPen(pen);
      for (unsigned i=1; i<points.size(); ++i)
      {
        painter.drawLine(QLineF(convX(points[i-1].t),convY(points[i-1].h2),
                                convX(points[i].t),convY(points[i].h2)));
      }
    }

    // Os titulos dos eixos
    QFont font = painter.font();
    font.setPixelSize(fontSizePx);
    painter.setFont(font);
    pen.setWidth(1);
    pen.setColor(Qt::black);
    painter.setPen(pen);
    // Eixo horixontal
    painter.drawText(QRectF(convX(maxX)+imgMarginPx/5.0, convY(0.0)-imgMarginPx/2.0,
                            4.0*imgMarginPx/5.0, imgMarginPx),
                     Qt::AlignVCenter|Qt::AlignLeft,
                     "t");
    // Eixo vertical
    painter.drawText(QRectF(convX(minX)-imgMarginPx/2.0, 0.0,
                            imgMarginPx, 4.0*imgMarginPx/5.0),
                     Qt::AlignHCenter|Qt::AlignBottom,
                     "h");
    // Os limites dos eixos
    font.setPixelSize(2*fontSizePx/3);
    painter.setFont(font);
    // Eixo horixontal
    painter.drawText(QRectF(0, convY(0.0)-imgMarginPx,
                            4.0*imgMarginPx/5.0, imgMarginPx),
                     Qt::AlignBottom|Qt::AlignRight,
                     QString::number(0.0));
    painter.drawText(QRectF(0, convY(maxY),
                            4.0*imgMarginPx/5.0, imgMarginPx),
                     Qt::AlignTop|Qt::AlignRight,
                     QString::number(100.0*maxY)); // maxY em m; 100*maxY em cm
    painter.drawText(QRectF(0, 0,
                            4.0*imgMarginPx/5.0, 4.0*imgMarginPx/5.0),
                     Qt::AlignBottom|Qt::AlignRight,
                     "cm");
    // Eixo vertical
    painter.drawText(QRectF(convX(minX), convY(0.0)+imgMarginPx/5.0,
                            imgMarginPx, 4.0*imgMarginPx/5.0),
                     Qt::AlignTop|Qt::AlignLeft,
                     QString::number(int(round(minX/60.0)))); // minX em s; minX/60 em min
    painter.drawText(QRectF(convX(maxX)-imgMarginPx, convY(0.0)+imgMarginPx/5.0,
                            imgMarginPx, 4.0*imgMarginPx/5.0),
                     Qt::AlignTop|Qt::AlignRight,
                     QString::number(int(round(maxX/60.0)))); // maxX em s; maxX/60 em min
    painter.drawText(QRectF(convX(maxX)+imgMarginPx/5.0, convY(0.0)+imgMarginPx/5.0,
                            4.0*imgMarginPx/5.0, 4.0*imgMarginPx/5.0),
                     Qt::AlignTop|Qt::AlignLeft,
                     "min");
    // Legenda das curvas
    // H1
    pen.setColor(Qt::blue);
    painter.setPen(pen);
    painter.drawText(QRectF(convX((maxX+minX)/2.0)-3.0*imgMarginPx, 0.0,
                            3.0*imgMarginPx, 4.0*imgMarginPx/5.0),
                     Qt::AlignRight|Qt::AlignBottom,
                     "h1 ");
    // H2
    pen.setColor(Qt::red);
    painter.setPen(pen);
    painter.drawText(QRectF(convX((maxX+minX)/2.0), 0.0,
                            3.0*imgMarginPx, 4.0*imgMarginPx/5.0),
                     Qt::AlignLeft|Qt::AlignBottom,
                     " h2");
  }

  // Conclui o desenho
  painter.end();

  // Exibe a imagem no QLabel
  ui->image->setPixmap(img);
}

void SupClienteQt::resizeEvent(QResizeEvent* event)
{
  // Chama a funcao de redimensionamento original da classe base (QMainWindow)
  QMainWindow::resizeEvent(event);

  if (event->size() != event->oldSize())
  {
    drawImg();
  }
}
