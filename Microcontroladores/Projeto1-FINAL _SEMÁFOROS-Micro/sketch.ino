// Projeto1 de Microcontroladores - SEMÁFOROS
// Autora: Isadora Martins 

// >>> Definições dos Pinos:
// Usar 'constexpr int' é mais seguro e moderno que '#define'.
// Assim, compilador entende também o tipo da variável, ajudando a evitar bugs.
constexpr int VERMELHO1 = 8;
constexpr int AMARELO1 = 6;
constexpr int VERDE1 = 4;
constexpr int VERMELHO2 = 7;
constexpr int AMARELO2 = 5;
constexpr int VERDE2 = 3;
constexpr int PED_VERMELHO = 10;
constexpr int PED_VERDE = 9;
constexpr int BOTAO = 2; // Pino de Interrupção Externa

// >>> Estados do Semáforo Normal:
// Usar 'enum' torna o código mais legível e seguro que usar propriamente números.
enum estado_semaforo
{ S0, S1, S2, S3 }; // Estados do ciclo normal.
estado_semaforo estado_atual = S0; // Estado inicial do ciclo normal.

// >>> Modos Principais de Operação:
// Controla a máquina de estados principal (qual bloco do 'switch' no loop() será executado).
enum modo_operacao
{ modo_normal, modo_piscante, modo_pedestre }; // Modos principais.
modo_operacao modo_atual = modo_normal; // Modo inicial do sistema.

// >>> Protótipos das Funções:
// "Avisam" ao compilador que essas funções existem e serão definidas mais abaixo.
// Necessário aqui pois elas são chamadas no setup() e loop() antes de serem definidas.
void sinalizar_pedestre();
void setar_luzes(estado_semaforo estado);
void setar_luzes_modo_pedestre();
void setar_luzes_modo_piscante(boolean &luz_acesa); // '&' = Passagem por referência.

// >>> Variáveis de Tempo (para lógica não-bloqueante com millis())
unsigned long tempo_ultima_mudanca = 0; // Armazena o 'tempo' (millis()) da última mudança de estado/luz.

// Usar 'const long' para intervalos é uma boa prática, pois os valores são fixos.
// Aqui é onde se pode alterar todo o tempo de execução do código conforme você quiser.
const long intervalo_normal = 2000; // Tempo de duração de cada estado S0-S3 (em ms).
const long intervalo_piscante = 500; // Intervalo de pisca do modo S4 (em ms).
const long intervalo_pedestre = 5000; // Tempo que o pedestre tem para atravessar (em ms).

// >>> Variáveis "Bandeira" e de Controle
boolean luz_piscante_acesa = false; // Controla se o LED amarelo está aceso ou apagado no modo piscante.

// 'volatile' é ideal para variáveis modificadas por interrupções.
// Avisa ao compilador que o valor pode mudar a qualquer momento, impedindo otimizações indevidas.
volatile boolean botao_apertado = false; // "Bandeira" levantada quando o botão é pressionado.
volatile unsigned long ultimo_aperto_botao = 0; // Usado para o 'debounce' do botão na interrupção.

// =======================================================
// SETUP: Executado uma única vez ao ligar o Arduino.
// =======================================================
void setup()
{
  // Configura os pinos dos LEDs como SAÍDA (OUTPUT)
  pinMode(VERDE1,OUTPUT);
  pinMode(AMARELO1,OUTPUT);
  pinMode(VERMELHO1,OUTPUT);
  pinMode(VERDE2,OUTPUT);
  pinMode(AMARELO2,OUTPUT);
  pinMode(VERMELHO2,OUTPUT);
  pinMode(PED_VERMELHO,OUTPUT);
  pinMode(PED_VERDE,OUTPUT);

  // Configura o pino do botão como ENTRADA (INPUT).
  // INPUT_PULLUP ativa um resistor interno que "puxa" o pino para HIGH (5V).
  // Quando o botão (conectado ao GND) é pressionado, o pino vai para LOW (0V).
  pinMode(BOTAO,INPUT_PULLUP);

  // Inicia a comunicação serial para debug e comandos (velocidade padrão 9600bps).
  Serial.begin(9600);
  Serial.println(">>> START!"); // Mensagem inicial no Monitor Serial

  // >>> Configurando a Interrupção Externa:
  // digitalPinToInterrupt(BOTAO): Traduz o número do pino (2) para o número da interrupção (INT0).
  // sinalizar_pedestre: Nome da função a ser executada quando a interrupção ocorrer.
  // FALLING: Define o gatilho da interrupção para a BORDA DE DESCIDA (quando o pino vai de HIGH para LOW).
  attachInterrupt(digitalPinToInterrupt(BOTAO),sinalizar_pedestre,FALLING);

  // Define o estado inicial das luzes chamando a função mestra.
  setar_luzes(S0);
  
  // Marca o tempo inicial para a lógica millis() começar a contar.
  tempo_ultima_mudanca = millis();
  // Pequena pausa para estabilizar a comunicação serial no início (evita "lixo").
  delay(100);

  // Limpa qualquer dado residual que possa estar no buffer serial na inicialização.
  while (Serial.available())
  { Serial.read(); }
}

// =======================================================
// LOOP: Executado continuamente durante o programa.
// =======================================================
void loop()
{  
  // ===== TAREFA 1: Checar Comandos da Serial =====
  // Esta parte roda a cada ciclo do loop, tornando a resposta a comandos instantânea.
  if (Serial.available() > 0) // Verifica se há dados esperando para serem lidos.
  {
  	String comando = Serial.readString(); // Lê a string completa enviada.
    // === Normalização da Entrada ===
    comando.trim(); // Remove espaços em branco no início e fim.
    comando.replace("á", "a"); // Substitui 'á' por 'a' (minúsculo).
    comando.replace("Á", "a"); // Substitui 'Á' por 'a' (maiúsculo).
    comando.toUpperCase(); // Converte toda a string para MAIÚSCULAS.
    // Agora, "amarelo", " Amarelo ", "AMARELO", "amárelo" etc., viram "AMARELO".

    // Verifica o comando normalizado
  	if (comando == "AMARELO")
  	{
      // Muda para o modo piscante APENAS se já não estiver nele.
      if (modo_atual != modo_piscante)
      {
        modo_atual = modo_piscante; // Atualiza o estado principal.
        Serial.println(comando); // Feedback para o usuário (retorno do comando).
        tempo_ultima_mudanca = millis(); // Reinicia o timer para a lógica do modo piscante.
        luz_piscante_acesa = false; // Garante que o pisca comece apagado.
      }
      // Limpa o buffer caso haja mais dados.
      while (Serial.available())
      { Serial.read(); }
    }
    // Checa o comando normalizado.
    else if (comando == "SEMAFORO")
    { 
      // Volta ao modo normal APENAS se já não estiver nele.
      if (modo_atual != modo_normal)
      {
        modo_atual = modo_normal; // Atualiza o estado principal.
        Serial.println(comando); // Feedback para o usuário (retorno do comando).
        estado_atual = S0; // Reinicia o ciclo do semáforo normal para S0.
        tempo_ultima_mudanca = millis(); // Reinicia o timer para a lógica do modo normal.
        setar_luzes(S0); // Acende imediatamente as luzes do S0.
      }
      while (Serial.available())
      { Serial.read(); }
    }
    // Se o comando não for reconhecido E não for uma string vazia ("fantasma" da serial).
    else if (comando.length() > 0)
    {
      Serial.print(comando);
      Serial.println(" - Comando não encontrado! (Digite AMARELO ou SEMÁFORO)");
      while (Serial.available())
      { Serial.read(); }
    }
  }
  // Fim da checagem Serial

  // ===== TAREFA 2: Máquina de Estados Principal =====
  // Obtém o tempo atual UMA VEZ no início de cada loop para consistência.
  unsigned long tempo_atual = millis();

  // A estrutura 'switch' executa o bloco de código correspondente ao 'modo_atual'.
  // Garante que apenas UM modo de operação esteja ativo por vez.
  switch (modo_atual)
  { 
    // === MODO PISCANTE ===
    case modo_piscante:
    {
      // Lógica não-bloqueante: Verifica se já passou o tempo do intervalo piscante.
      if (tempo_atual - tempo_ultima_mudanca >= intervalo_piscante)
      {
        tempo_ultima_mudanca = tempo_atual; // Reinicia o timer para o próximo pisca.
        // Chama a função que inverte o estado das luzes amarelas.
        // Passa 'luz_piscante_acesa' por referência (&) para que a função possa alterá-la.
        setar_luzes_modo_piscante(luz_piscante_acesa);
      }
      break; // Sai do switch após executar este case.
    }
    // === MODO PEDESTRE ===
    case modo_pedestre:
    { 
      // Lógica não-bloqueante: Verifica se já passou o tempo para o pedestre atravessar.
      if (tempo_atual - tempo_ultima_mudanca >= intervalo_pedestre) 
      {
        Serial.println("Modo pedestre DESATIVADO!"); // Feedback
        modo_atual = modo_normal; // Volta o estado principal para o modo normal.
        tempo_ultima_mudanca = tempo_atual; // Reinicia o timer para o modo normal.
        estado_atual = S0; // Define o próximo estado do modo normal como S0.
        setar_luzes(S0); // Acende as luzes do S0 imediatamente.
      }
      // Se o tempo não passou, não faz nada (deixa o pedestre atravessar).
      break; // Sai do switch.
    } 
    // === MODO NORMAL (S0-S3) ===
    case modo_normal:
    {    
      // Lógica não-bloqueante: Verifica se já passou o tempo do estado atual (S0, S1, S2 ou S3).
      if (tempo_atual - tempo_ultima_mudanca >= intervalo_normal)
      {
        tempo_ultima_mudanca = tempo_atual; // Reinicia o timer para o próximo estado.

        // 1. PRIMEIRO, decide qual será o PRÓXIMO estado ou ação.
        estado_semaforo proximo_estado_calculado; // Variável temporária para o cálculo
        boolean mudar_para_pedestre = false; // Flag local para a decisão

        if (estado_atual == S3) // Se acabamos de completar o ciclo (estávamos em S3)...
        {
          // >>> Seção Crítica: garante que a leitura e escrita na variável
          // 'botao_apertado' (que é 'volatile') não seja interrompida no meio.
          noInterrupts(); // Desabilita TODAS as interrupções temporariamente (por nanossegundos).
          boolean pedestre_chamou = botao_apertado; // Copia o valor da bandeira para uma variável local.
          botao_apertado = false; // Abaixa a bandeira original IMEDIATAMENTE.
          interrupts(); // Reabilita as interrupções.
          // FIM DA SEÇÃO CRÍTICA.

          // Agora, toma a decisão com base na cópia local segura ('pedestre_chamou').  
          if (pedestre_chamou == true) // ...e o pedestre TINHA apertado o botão...
          { mudar_para_pedestre = true; } // Sinaliza para mudar para o modo pedestre.
          else // Se o botão não foi apertado...
          { proximo_estado_calculado = S0; } // O próximo estado é S0 (reinicia o ciclo).
        }

        else // Se não estávamos em S3...
        {
          // Avança para o próximo estado do ciclo normal (S0->S1, S1->S2, S2->S3).
          // A conversão '(estado_semaforo)' é necessária para somar 1 a um enum.
          proximo_estado_calculado = (estado_semaforo)(estado_atual + 1); // O próximo estado é S0 (reinicia o ciclo).
        }

        // 2. Agora, executamos a transição de estado/modo e atualizamos as luzes.
        if (mudar_para_pedestre) // A decisão foi mudar para o modo pedestre?
        {
          modo_atual = modo_pedestre; // Muda o MODO principal.
          Serial.println("Modo pedestre ATIVADO!");
          // tempo_ultima_mudanca já havia sido atualizado para contar o tempo do pedestre.
          setar_luzes_modo_pedestre(); // Define as luzes do modo pedestre AGORA.
        } 
        else // Se não, continuamos no modo normal...
        {
           // ...atualiza o estado atual para ser o próximo estado calculado...
           estado_atual = proximo_estado_calculado; 
           // ...e acende as luzes do novo estado IMEDIATAMENTE.
           setar_luzes(estado_atual);
        }
      }
      // Se o tempo do 'intervalo_normal' não passou, não faz nada (mantém as luzes do estado atual).
      break; // Sai do switch.
    } // Fim do case modo_normal
  } // Fim do switch (modo_atual)
} // Fim do loop()

// =======================================================
// ISR (Interrupt Service Routine) - Função da Interrupção
// =======================================================
// Esta função é chamada AUTOMATICAMENTE pelo hardware do Arduino.
// sempre que o pino BOTAO (2) vai de HIGH para LOW (FALLING).
// PRECISA ser o mais RÁPIDA possível. SEM 'delay()', SEM 'Serial.print()'.
void sinalizar_pedestre()
{
  // Lógica de Debounce por Software + Checagem de Modo:
  // 1. (millis() - ultimo_aperto_botao > 50): Ignora o clique se ocorreu menos de 50ms após o último clique válido (evita 'bouncing').
  // 2. (modo_atual == modo_normal): Ignora o clique se o sistema não estiver no modo normal (segurança).
  if (millis() - ultimo_aperto_botao > 50 && (modo_atual == modo_normal)) 
  {
    botao_apertado = true; // "Levanta a bandeira" para o loop() ver.
    ultimo_aperto_botao = millis(); // Marca o tempo deste clique válido para o próximo debounce.
  }
}

// =======================================================
// FUNÇÕES AUXILIARES ("Mestras" das Luzes)
// =======================================================

// === Função para os MODOS NORMAIS (S0-S3) ===
void setar_luzes(estado_semaforo estado)
{
  // 1. Define estado base: Pedestre VERMELHO, Carros APAGADOS.
  digitalWrite(PED_VERDE,LOW);
  digitalWrite(PED_VERMELHO,HIGH);
  digitalWrite(VERDE1,LOW);
  digitalWrite(AMARELO1,LOW);
  digitalWrite(VERMELHO1,LOW);
  digitalWrite(VERDE2,LOW);
  digitalWrite(AMARELO2,LOW);
  digitalWrite(VERMELHO2,LOW);

  // 2. Acende APENAS as luzes necessárias para o estado S0-S3.
  switch (estado)
  {
    // ===== ESTADO S0: S1 Vermelho | S2 Verde =====
    case S0:
      digitalWrite(VERMELHO1,HIGH);
      digitalWrite(VERDE2,HIGH);
      break;
    // ===== ESTADO S1: S1 Vermelho | S2 Amarelo =====
    case S1:
      digitalWrite(VERMELHO1,HIGH);
      digitalWrite(AMARELO2,HIGH);
      break;
    // ===== ESTADO S2: S1 Verde | S2 Vermelho =====
    case S2:
      digitalWrite(VERDE1,HIGH);
      digitalWrite(VERMELHO2,HIGH);
      break;
    // ===== ESTADO S3: S1 Amarelo | S2 Vermelho =====
    case S3:
      digitalWrite(AMARELO1,HIGH);
      digitalWrite(VERMELHO2,HIGH);
      break;
  }
}

// === Função para o MODO PEDESTRE ===
void setar_luzes_modo_pedestre()
{
  // Acende: Carros VERMELHOS, Pedestre VERDE.
  digitalWrite(PED_VERMELHO,LOW);
  digitalWrite(PED_VERDE,HIGH);
  digitalWrite(VERMELHO1,HIGH);
  digitalWrite(AMARELO1,LOW);
  digitalWrite(VERDE1,LOW);
  digitalWrite(VERMELHO2,HIGH);
  digitalWrite(AMARELO2,LOW);
  digitalWrite(VERDE2,LOW);
}

// === Função para o MODO PISCANTE ===
// ===== ESTADO S4: Amarelos Piscando =====
void setar_luzes_modo_piscante(boolean &luz_acesa) // Recebe a flag por REFERÊNCIA (&)
{ 
  if (luz_acesa == true) // Se estava aceso...
  {
    // Apaga os amarelos.
    digitalWrite(AMARELO1,LOW);
    digitalWrite(AMARELO2,LOW);
    luz_acesa = false; // Atualiza a flag original no loop().
  }
  else // Se estava apagado...
  {
    // Garante que TUDO mais esteja apagado (carros e pedestre vermelho).
    digitalWrite(PED_VERDE,LOW);
    digitalWrite(PED_VERMELHO,HIGH);
    digitalWrite(VERDE1,LOW);
    digitalWrite(VERMELHO1,LOW);
    digitalWrite(VERDE2,LOW);
    digitalWrite(VERMELHO2,LOW);
    // Acende os amarelos.
    digitalWrite(AMARELO1,HIGH);
    digitalWrite(AMARELO2,HIGH);
    luz_acesa = true; // Atualiza a flag original no loop().
  }
}