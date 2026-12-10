const jokeElement = document.querySelector("#joke");
const statusElement = document.querySelector("#status");
const attributionElement = document.querySelector("#attribution");
const button = document.querySelector("#new-joke");

const API_URL = "https://v2.jokeapi.dev/joke/Any?safe-mode&blacklistFlags=nsfw,religious,political,racist,sexist,explicit";

async function getJoke() {
  button.disabled = true;
  button.classList.add("loading");
  statusElement.textContent = "Finding a good one…";
  jokeElement.textContent = "";
  attributionElement.textContent = "";

  const controller = new AbortController();
  const timeout = window.setTimeout(() => controller.abort(), 10000);

  try {
    const response = await fetch(API_URL, {
      headers: { Accept: "application/json" },
      signal: controller.signal,
    });

    if (!response.ok) {
      throw new Error(`Joke service returned HTTP ${response.status}`);
    }

    const data = await response.json();
    if (data.error) {
      throw new Error("The joke service couldn't find a joke right now.");
    }

    const text = data.type === "twopart"
      ? `${data.setup}\n\n${data.delivery}`
      : data.joke;

    if (typeof text !== "string" || text.trim() === "") {
      throw new Error("The joke service returned an empty joke.");
    }

    jokeElement.textContent = text;
    statusElement.textContent = data.category ? `${data.category} joke` : "Here's your joke";
    attributionElement.textContent = "Hope that got a smile.";
  } catch (error) {
    statusElement.textContent = "Couldn't fetch a joke.";
    jokeElement.textContent = error.name === "AbortError"
      ? "The request took too long. Check your connection and try again."
      : "Please check your internet connection and try again.";
    attributionElement.textContent = "No joke was loaded; your button is ready to retry.";
  } finally {
    window.clearTimeout(timeout);
    button.disabled = false;
    button.classList.remove("loading");
  }
}

button.addEventListener("click", getJoke);
getJoke();
