const mqtt = require('mqtt')

const MQTT_BROKER = process.env.MQTT_BROKER || 'mqtt://broker.hivemq.com:1883'
const MQTT_TOPICO = process.env.MQTT_TOPICO || 'safezone/fechadura/acesso'

exports.liberarFechadura = () => {
  try {
    const client = mqtt.connect(MQTT_BROKER, { connectTimeout: 4000 })

    client.on('connect', () => {
      console.log('[MQTT] Conectado ao broker HiveMQ. Enviando comando ABRIR para a fechadura...')
      client.publish(MQTT_TOPICO, 'ABRIR', { qos: 1 }, (err) => {
        if (err) {
          console.error('[MQTT] Erro ao publicar mensagem para a fechadura:', err)
        } else {
          console.log('[MQTT] Comando ABRIR enviado com sucesso!')
        }
        client.end()
      })
    })

    client.on('error', (err) => {
      console.error('[MQTT] Erro de conexao com o broker MQTT:', err.message)
      client.end()
    })
  } catch (err) {
    console.error('[MQTT] Excecao ao acionar fechadura:', err.message)
  }
}
