
import java.io.*;
import java.net.*;

public class Comunicacion {

    public static void main(String[] args) {

        Process procesoPython = null;
        ServerSocket servidor = null;
        Socket cliente = null;

        try {
            ProcessBuilder constructor = new ProcessBuilder(
                "python",
                "-u",
                ".\\PYTHON\\logica.py"
            );

            constructor.redirectError(ProcessBuilder.Redirect.INHERIT);
            procesoPython = constructor.start();

            BufferedReader salidaPython = new BufferedReader(
                new InputStreamReader(procesoPython.getInputStream())
            );

            BufferedWriter entradaPython = new BufferedWriter(
                new OutputStreamWriter(procesoPython.getOutputStream())
            );

            servidor = new ServerSocket(5000);

            System.out.println("Servidor Java iniciado.");
            System.out.println("Python iniciado correctamente.");
            System.out.println("Esperando conexion con C++...");

            cliente = servidor.accept();

            System.out.println("C++ conectado correctamente con Java.");

            BufferedReader entradaCliente = new BufferedReader(
                new InputStreamReader(cliente.getInputStream())
            );

            PrintWriter salidaCliente = new PrintWriter(
                cliente.getOutputStream(), true
            );

            String mensaje;

            while ((mensaje = entradaCliente.readLine()) != null) {

                entradaPython.write(mensaje);
                entradaPython.newLine();
                entradaPython.flush();

                String respuesta = salidaPython.readLine();

                if (respuesta == null) {
                    System.out.println("Python no envio respuesta.");
                    break;
                }

                System.out.println("Respuesta de Python: " + respuesta);
                salidaCliente.println(respuesta);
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


