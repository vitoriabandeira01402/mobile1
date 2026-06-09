package com.aluno.iotmobile

import com.hivemq.client.mqtt.MqttClient
import com.hivemq.client.mqtt.mqtt3.Mqtt3AsyncClient
import com.hivemq.client.mqtt.mqtt3.message.publish.Mqtt3Publish
import java.nio.charset.StandardCharsets
import java.util.UUID

class MqttHandler {

    private lateinit var client: Mqtt3AsyncClient

    // Configurações do broker HiveMQ Cloud
    // IMPORTANTE: Substitua pelos seus dados do HiveMQ Cloud
    companion object {
        private const val BROKER_HOST = "broker.hivemq.com" // Broker público para testes
        private const val BROKER_PORT = 1883
        // Para HiveMQ Cloud (TLS), use a porta 8883 e configure SSL
        // private const val BROKER_HOST = "SEU_CLUSTER.s1.eu.hivemq.cloud"
        // private const val BROKER_PORT = 8883
        // private const val USERNAME = "seu_usuario"
        // private const val PASSWORD = "sua_senha"
    }

    fun connect(onConnected: () -> Unit, onError: (String) -> Unit) {
        try {
            client = MqttClient.builder()
                .useMqttVersion3()
                .identifier("android-app-" + UUID.randomUUID().toString().substring(0, 8))
                .serverHost(BROKER_HOST)
                .serverPort(BROKER_PORT)
                .buildAsync()

            client.connectWith()
                .keepAlive(60)
                .send()
                .whenComplete { _, throwable ->
                    if (throwable != null) {
                        onError(throwable.message ?: "Erro desconhecido")
                    } else {
                        onConnected()
                    }
                }
        } catch (e: Exception) {
            onError(e.message ?: "Erro ao criar cliente MQTT")
        }
    }

    fun publish(topic: String, message: String) {
        if (!::client.isInitialized) return

        client.publishWith()
            .topic(topic)
            .payload(message.toByteArray(StandardCharsets.UTF_8))
            .send()
    }

    fun subscribe(topic: String, onMessageReceived: (String) -> Unit) {
        if (!::client.isInitialized) return

        client.subscribeWith()
            .topicFilter(topic)
            .callback { publish: Mqtt3Publish ->
                val message = String(publish.payloadAsBytes, StandardCharsets.UTF_8)
                onMessageReceived(message)
            }
            .send()
    }

    fun disconnect() {
        if (::client.isInitialized) {
            client.disconnect()
        }
    }
}
