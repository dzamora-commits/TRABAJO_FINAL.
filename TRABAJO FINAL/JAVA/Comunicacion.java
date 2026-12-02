import java.io.*;
import java.net.*;

public class Comunicacion {

    public static void main(String[] args) {

        Process procesoPython = null;
        ServerSocket servidor = null;
        Socket cliente = null;

        try {

            // Iniciar el programa de Python
            procesoPython = new ProcessBuilder(
                "python", "-u", ".\\PYTHON\\logica.py"
            ).start();

            BufferedReader salidaPython = new BufferedReader(
                new InputStreamReader(procesoPython.getInputStream())
            );

            BufferedWriter entradaPython = new BufferedWriter(
                new OutputStreamWriter(procesoPython.getOutputStream())
            );

            // Crear servidor para conectar con C++
            servidor = new ServerSocket(5000);

            System.out.println("Servidor Java iniciado.");
            System.out.println("Esperando conexion con C++...");

            cliente = servidor.accept();

            System.out.println("C++ conectado correctamente.");

            BufferedReader entradaCliente = new BufferedReader(
                new InputStreamReader(cliente.getInputStream())
            );

            PrintWriter salidaCliente = new PrintWriter(
                cliente.getOutputStream(), true
            );

            String mensaje;

            // Comunicación entre C++ y Python
            while ((mensaje = entradaCliente.readLine()) != null) {

                entradaPython.write(mensaje);
                entradaPython.newLine();
                entradaPython.flush();

                String respuesta = salidaPython.readLine();

                if (respuesta != null) {
                    salidaCliente.println(respuesta);
                }
            }

        } catch (Exception e) {

            System.out.println("Error: " + e.getMessage());

        } finally {

            try {
                if (cliente != null) cliente.close();
                if (servidor != null) servidor.close();
                if (procesoPython != null) procesoPython.destroy();
            } catch (IOException e) {
                System.out.println("Error al cerrar: " + e.getMessage());
            }
        }
    }
}
