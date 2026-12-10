# Quick Laugh — Random Joke Generator

A small, responsive browser app that fetches a fresh random joke from [JokeAPI](https://jokeapi.dev/). It uses the API's safe mode and excludes adult, religious, political, racist, and sexist content.

## Run locally

Open `index.html` in a browser, or serve this directory with any static file server:

```sh
python3 -m http.server 8000
```

Then visit <http://localhost:8000/tools/joke-generator/> when serving from the repository root, or <http://localhost:8000/> when serving this directory.

The app needs an internet connection to contact JokeAPI. If the request fails or times out, it displays a retry-friendly message. No API key or backend is required.
