package com.aluno.iotmobile

import android.os.Bundle
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import com.aluno.iotmobile.databinding.ActivityMainBinding
import com.google.firebase.database.FirebaseDatabase
import java.text.SimpleDateFormat
import java.util.*

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding
    private lateinit var mqttHandler: MqttHandler

    private var temperaturaAtual: String = "--"
    private var umidadeAtual: String = "--"

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        // Inicializa o handler MQTT
        mqttHandler = MqttHandler()

        // Conecta ao broker HiveMQ
        conectarMQTT()

        // Botão ENVIAR - publica nome e ângulo no HiveMQ
        binding.btnEnviar.setOnClickListener {
            val nome = binding.etNome.text.toString().trim()
            val grau = binding.etGrau.text.toString().trim()

            if (nome.isEmpty()) {
                Toast.makeText(this, "Digite o nome", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            if (grau.isEmpty()) {
                Toast.makeText(this, "Digite o grau (0-180)", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            val anguloInt = grau.toIntOrNull()
            if (anguloInt == null || anguloInt < 0 || anguloInt > 180) {
                Toast.makeText(this, "Grau deve ser entre 0 e 180", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            // Publica nos tópicos MQTT
            mqttHandler.publish("aluno/nome", nome)
            mqttHandler.publish("aluno/angulo", grau)

            Toast.makeText(this, "Dados enviados via MQTT!", Toast.LENGTH_SHORT).show()
        }

        // Botão LER SENSORES - solicita leitura ao ESP32
        binding.btnLerSensores.setOnClickListener {
            mqttHandler.publish("aluno/ler", "1")
            Toast.makeText(this, "Solicitando leitura dos sensores...", Toast.LENGTH_SHORT).show()
        }

        // Botão SALVAR - envia para Firebase
        binding.btnSalvar.setOnClickListener {
            val nome = binding.etNome.text.toString().trim()
            val grau = binding.etGrau.text.toString().trim()

            if (nome.isEmpty() || grau.isEmpty()) {
                Toast.makeText(this, "Preencha nome e grau antes de salvar", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            if (temperaturaAtual == "--" || umidadeAtual == "--") {
                Toast.makeText(this, "Aguarde a leitura dos sensores", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            salvarNoFirebase(nome, grau, temperaturaAtual, umidadeAtual)
        }
    }

    private fun conectarMQTT() {
        mqttHandler.connect(
            onConnected = {
                runOnUiThread {
                    Toast.makeText(this, "Conectado ao HiveMQ!", Toast.LENGTH_SHORT).show()
                    binding.tvStatus.text = "Status: Conectado"
                }

                // Inscreve nos tópicos de temperatura e umidade do ESP32
                mqttHandler.subscribe("aluno/temperatura") { mensagem ->
                    runOnUiThread {
                        temperaturaAtual = mensagem
                        binding.tvTemperatura.text = "Temperatura: ${mensagem}°C"
                    }
                }

                mqttHandler.subscribe("aluno/umidade") { mensagem ->
                    runOnUiThread {
                        umidadeAtual = mensagem
                        binding.tvUmidade.text = "Umidade: ${mensagem}%"
                    }
                }
            },
            onError = { erro ->
                runOnUiThread {
                    Toast.makeText(this, "Erro MQTT: $erro", Toast.LENGTH_LONG).show()
                    binding.tvStatus.text = "Status: Desconectado"
                }
            }
        )
    }

    private fun salvarNoFirebase(nome: String, grau: String, temperatura: String, umidade: String) {
        val database = FirebaseDatabase.getInstance()
        val registrosRef = database.getReference("registros")

        val dataHora = SimpleDateFormat("dd/MM/yyyy HH:mm:ss", Locale.getDefault()).format(Date())

        val registro = hashMapOf(
            "data_hora" to dataHora,
            "nome" to nome,
            "grau" to grau,
            "temperatura" to temperatura,
            "umidade" to umidade
        )

        registrosRef.push().setValue(registro)
            .addOnSuccessListener {
                Toast.makeText(this, "Registro salvo no Firebase!", Toast.LENGTH_SHORT).show()
            }
            .addOnFailureListener { e ->
                Toast.makeText(this, "Erro ao salvar: ${e.message}", Toast.LENGTH_LONG).show()
            }
    }

    override fun onDestroy() {
        super.onDestroy()
        mqttHandler.disconnect()
    }
}
