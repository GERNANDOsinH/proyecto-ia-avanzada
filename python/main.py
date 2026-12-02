import numpy as np
import matplotlib.pyplot as plt
from pathlib import Path


def graficar_convergencia(carpeta, por_tiempo=False, guardar=False):
    carpeta = Path(carpeta)
    plt.figure(figsize=(12, 6))

    for archivo in sorted(carpeta.glob("*.csv")):
        datos = np.loadtxt(
            archivo,
            delimiter=",",
            skiprows=1,
            ndmin=2
        )
        tiempo = datos[:, 0] / 1000
        iteraciones = datos[:, 1]
        funcion_objetivo = datos[:, 2]

        x = tiempo if por_tiempo else iteraciones

        plt.step(
            x,
            funcion_objetivo,
            where="post",
            label=archivo.stem,
            linewidth=1.5
        )

    plt.xlabel("Tiempo (s)" if por_tiempo else "Iteración")
    plt.ylabel("Función objetivo")
    plt.title("Comparación de convergencia")
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()

    if guardar:
        nombre = "convergencia_tiempo" if por_tiempo else "convergencia_iteraciones"
        plt.savefig(f"{nombre}.pdf", bbox_inches="tight")
        plt.savefig(f"{nombre}.png", dpi=300, bbox_inches="tight")

    plt.show()

def graficar_distribucion(carpeta, guardar=False):
    carpeta = Path(carpeta)
    resultados = []

    for archivo in sorted(carpeta.glob("*.csv")):
        datos = np.loadtxt(
            archivo,
            delimiter=",",
            skiprows=1,
            ndmin=2
        )

        resultados.append(datos[-1, 2])

    resultados = np.array(resultados)

    if resultados.size == 0:
        raise ValueError("No se encontraron resultados.")

    plt.figure(figsize=(6, 8))

    plt.boxplot(
        resultados,
        showmeans=True,
        patch_artist=True,
        widths=0.4
    )

    plt.xticks([1], ["Resultados finales"])
    plt.ylabel("Función objetivo")
    plt.title("Distribución de resultados finales")
    plt.grid(axis="y", alpha=0.3)
    plt.tight_layout()

    if guardar:
        plt.savefig("distribucion.pdf", bbox_inches="tight")
        plt.savefig("distribucion.png", dpi=300, bbox_inches="tight")

    plt.show()

graficar_distribucion("resultados/experiment-islands/4-islands/")