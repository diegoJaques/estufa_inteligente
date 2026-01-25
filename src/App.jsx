import React, { useState, useEffect } from 'react';
import mqtt from 'mqtt';
import './App.css';

const MQTT_CONFIG = {
  url: 'wss://broker.hivemq.com:8884/mqtt',
  options: {
    clientId: `estufa_dashboard_${Math.random().toString(16).slice(2, 8)}`,
    clean: true,
    reconnectPeriod: 5000,
  },
  topic: 'estufa/diego/#',
  topicAtuador: 'estufa/diego/atuador'
};

function App() {
  const [client, setClient] = useState(null);
  const [connectionStatus, setConnectionStatus] = useState('Desconectado');
  const [sensores, setSensores] = useState({
    temp: '--',
    umid: '--',
    lux: '--',
    led: 'OFF'
  });
  const [limiteUmidade, setLimiteUmidade] = useState('');
  const [limiteAtual, setLimiteAtual] = useState('50');
  const [historico, setHistorico] = useState([]);

  const addHistorico = (mensagem) => {
    const timestamp = new Date().toLocaleTimeString('pt-BR');
    setHistorico(prev => [{ mensagem, timestamp }, ...prev].slice(0, 20));
  };

  useEffect(() => {
    setConnectionStatus('Conectando...');
    const mqttClient = mqtt.connect(MQTT_CONFIG.url, MQTT_CONFIG.options);

    mqttClient.on('connect', () => {
      console.log('Conectado ao Broker MQTT!');
      setConnectionStatus('Conectado');
      mqttClient.subscribe(MQTT_CONFIG.topic);
    });

    mqttClient.on('error', () => setConnectionStatus('Erro'));
    mqttClient.on('offline', () => setConnectionStatus('Offline'));
    mqttClient.on('reconnect', () => setConnectionStatus('Reconectando...'));

    mqttClient.on('message', (topic, message) => {
      const valor = message.toString();

      if (topic.includes('temperatura')) {
        setSensores(s => ({ ...s, temp: valor }));
        addHistorico(`Temperatura: ${valor}°C`);
      }
      if (topic.includes('umidade') && !topic.includes('solo')) {
        setSensores(s => ({ ...s, umid: valor }));
        addHistorico(`Umidade: ${valor}%`);
      }
      if (topic.includes('luminosidade')) {
        setSensores(s => ({ ...s, lux: valor }));
        addHistorico(`Luminosidade: ${valor} lux`);
      }
      if (topic.includes('status_led')) {
        setSensores(s => ({ ...s, led: valor }));
        addHistorico(`LED: ${valor}`);
      }
      if (topic.includes('limite')) {
        setLimiteAtual(valor);
        addHistorico(`Limite atualizado: ${valor}%`);
      }
    });

    setClient(mqttClient);
    return () => mqttClient.end();
  }, []);

  const enviarLimite = () => {
    if (client && client.connected && limiteUmidade && !isNaN(limiteUmidade)) {
      const valor = parseFloat(limiteUmidade);
      if (valor > 0 && valor <= 100) {
        client.publish(MQTT_CONFIG.topicAtuador, String(valor));
        addHistorico(`Limite definido: ${valor}%`);
        setLimiteUmidade('');
      }
    }
  };

  return (
    <div className="app-container">
      <header className="header">
        <h1>Dashboard Estufa Inteligente</h1>
        <div className={`status-badge ${connectionStatus === 'Conectado' ? 'connected' : 'disconnected'}`}>
          <span className="status-dot"></span>
          {connectionStatus}
        </div>
      </header>

      <main className="main-content">
        <section className="sensores-section">
          <h2>Sensores</h2>
          <div className="cards-grid">
            <div className="card temperatura">
              <div className="card-icon">🌡️</div>
              <div className="card-info">
                <span className="card-label">Temperatura</span>
                <span className="card-value">{sensores.temp}<small>°C</small></span>
              </div>
            </div>

            <div className="card umidade">
              <div className="card-icon">💧</div>
              <div className="card-info">
                <span className="card-label">Umidade do Ar</span>
                <span className="card-value">{sensores.umid}<small>%</small></span>
              </div>
            </div>

            <div className="card luminosidade">
              <div className="card-icon">☀️</div>
              <div className="card-info">
                <span className="card-label">Luminosidade</span>
                <span className="card-value">{sensores.lux}<small>lux</small></span>
              </div>
            </div>

            <div className={`card led ${sensores.led === 'ON' ? 'active' : ''}`}>
              <div className="card-icon">💡</div>
              <div className="card-info">
                <span className="card-label">Status LED</span>
                <span className="card-value">{sensores.led}</span>
              </div>
            </div>
          </div>
        </section>

        <section className="controle-section">
          <h2>Controle de Irrigação</h2>
          <div className="controle-card">
            <h3>💧 Limite de Umidade para Acionar LED</h3>
            <p className="controle-desc">Se a umidade do ar ficar abaixo deste valor, o LED será ligado automaticamente.</p>
            <p className="limite-atual">Limite atual: <strong>{limiteAtual}%</strong></p>
            <div className="input-group">
              <input
                type="number"
                min="1"
                max="100"
                value={limiteUmidade}
                onChange={(e) => setLimiteUmidade(e.target.value)}
                placeholder="1 a 100"
                className="input-field"
              />
              <button className="btn btn-primary" onClick={enviarLimite}>
                Definir
              </button>
            </div>
          </div>
        </section>

        <section className="historico-section">
          <h2>Histórico de Eventos</h2>
          <div className="historico-container">
            {historico.length === 0 ? (
              <p className="historico-vazio">Aguardando dados...</p>
            ) : (
              <ul className="historico-lista">
                {historico.map((item, index) => (
                  <li key={index} className="historico-item">
                    <span className="historico-time">{item.timestamp}</span>
                    <span className="historico-msg">{item.mensagem}</span>
                  </li>
                ))}
              </ul>
            )}
          </div>
        </section>
      </main>

      <footer className="footer">
        <p>Estufa IoT - MQTT via WebSocket</p>
      </footer>
    </div>
  );
}

export default App;
