#include <cjson/cJSON.h>
#include <ctype.h>
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define VERSION "1.1.0"
#ifndef API_URL
#define API_URL "https://graphql.anilist.co"
#endif

#define TOTAL 100
#define PER_PAGE 25
#define PAGES (TOTAL / PER_PAGE)
#define MAX_PAGE 200 /* AniList stops at 5000 entries: 200 x 25 */

typedef struct
{
  char *data;
  size_t len;
} Buffer;

static void print_help(const char *prog)
{
  printf("Usage: %s [NUMBER] [-n \"NAME\"]\n\n"
         "Shows one anime out of 100 freshly fetched ones.\n\n"
         "  NUMBER         pick from 1 to %d (random if omitted)\n"
         "  -n \"NAME\"      include your name in the output\n"
         "  -h, --help     show this help\n"
         "  -v, --version  show the version\n\n"
         "Examples:\n"
         "  %s\n"
         "  %s 42\n"
         "  %s 7 -n \"Alan\"\n",
         prog, TOTAL, prog, prog, prog);
}

/* Returns 1 only if s is a whole number from 1 to TOTAL */
static int parse_number(const char *s, int *out)
{
  char *end;
  if (!isdigit((unsigned char)s[0]))
    return 0;
  long v = strtol(s, &end, 10);
  if (*end != '\0' || v < 1 || v > TOTAL)
    return 0;
  *out = (int)v;
  return 1;
}

/* libcurl calls this for every chunk of the response */
static size_t on_data(char *chunk, size_t size, size_t n, void *userp)
{
  Buffer *buf = userp;
  size_t bytes = size * n;
  char *p = realloc(buf->data, buf->len + bytes + 1);
  if (!p)
    return 0; /* makes curl abort the transfer */
  buf->data = p;
  memcpy(buf->data + buf->len, chunk, bytes);
  buf->len += bytes;
  buf->data[buf->len] = '\0';
  return bytes;
}

/* One request body that asks for 4 random pages at once */
static void build_query(char *out, size_t size)
{
  int pages[PAGES];
  for (int i = 0; i < PAGES; i++)
  {
    int unique;
    do
    {
      pages[i] = rand() % MAX_PAGE + 1;
      unique = 1;
      for (int j = 0; j < i; j++)
        if (pages[j] == pages[i])
          unique = 0;
    } while (!unique);
  }

  size_t used = (size_t)snprintf(out, size, "{\"query\":\"{");
  for (int i = 0; i < PAGES; i++)
    used += (size_t)snprintf(
        out + used, size - used,
        "p%d:Page(page:%d,perPage:%d){media(type:ANIME,isAdult:false,"
        "sort:POPULARITY_DESC){title{english romaji}}} ",
        i, pages[i], PER_PAGE);
  snprintf(out + used, size - used, "}\"}");
}

/* Point curl at the certificates of whichever computer it runs on */
static void set_certificates(CURL *curl)
{
#ifdef _WIN32
  curl_easy_setopt(curl, CURLOPT_SSL_OPTIONS, (long)CURLSSLOPT_NATIVE_CA);
#else
  static const char *paths[] = {
      "/etc/ssl/certs/ca-certificates.crt", /* Debian, Ubuntu, Arch */
      "/etc/pki/tls/certs/ca-bundle.crt",   /* Fedora, RHEL */
      "/etc/ssl/ca-bundle.pem",             /* openSUSE */
      "/etc/ssl/cert.pem"                   /* Alpine */
  };
  for (size_t i = 0; i < sizeof paths / sizeof paths[0]; i++)
  {
    FILE *f = fopen(paths[i], "r");
    if (f)
    {
      fclose(f);
      curl_easy_setopt(curl, CURLOPT_CAINFO, paths[i]);
      return;
    }
  }
#endif
}

static char *fetch_json(const char *body)
{
  CURL *curl = curl_easy_init();
  if (!curl)
  {
    fprintf(stderr, "❌ Could not start libcurl.\n");
    return NULL;
  }

  Buffer buf = {NULL, 0};
  long status = 0;
  struct curl_slist *headers = NULL;
  headers = curl_slist_append(headers, "Content-Type: application/json");
  headers = curl_slist_append(headers, "Accept: application/json");

  curl_easy_setopt(curl, CURLOPT_URL, API_URL);
  curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, on_data);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buf);
  curl_easy_setopt(curl, CURLOPT_USERAGENT, "anime-dice/" VERSION);
  curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, ""); /* compression */
  curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
  curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

  set_certificates(curl);

  CURLcode rc = curl_easy_perform(curl);
  curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
  curl_slist_free_all(headers);
  curl_easy_cleanup(curl);

  if (rc != CURLE_OK)
    fprintf(stderr, "❌ Network error: %s\n", curl_easy_strerror(rc));
  else if (status == 429)
    fprintf(stderr, "⏳ Too many requests. Wait a minute and retry.\n");
  else if (status != 200)
    fprintf(stderr, "❌ API returned HTTP %ld\n", status);
  else
    return buf.data;

  free(buf.data);
  return NULL;
}

/* Collects up to TOTAL titles; the strings belong to the cJSON tree */
static int collect_titles(const cJSON *root, const char *titles[])
{
  const cJSON *data = cJSON_GetObjectItemCaseSensitive(root, "data");
  const cJSON *page, *item;
  int count = 0;

  cJSON_ArrayForEach(page, data)
  {
    const cJSON *media = cJSON_GetObjectItemCaseSensitive(page, "media");
    cJSON_ArrayForEach(item, media)
    {
      const cJSON *t = cJSON_GetObjectItemCaseSensitive(item, "title");
      const cJSON *name = cJSON_GetObjectItemCaseSensitive(t, "english");
      if (!cJSON_IsString(name)) /* no English title: use romaji */
        name = cJSON_GetObjectItemCaseSensitive(t, "romaji");
      if (cJSON_IsString(name) && count < TOTAL)
        titles[count++] = name->valuestring;
    }
  }
  return count;
}

int main(int argc, char *argv[])
{
  const char *user = NULL;
  int choice = 0; /* 0 means "not given" */

#ifdef _WIN32
  SetConsoleOutputCP(CP_UTF8); /* so emojis display */
#endif

  /* Check all arguments before touching the network */
  for (int i = 1; i < argc; i++)
  {
    const char *a = argv[i];

    if (!strcmp(a, "-h") || !strcmp(a, "--help"))
    {
      print_help(argv[0]);
      return 0;
    }
    if (!strcmp(a, "-v") || !strcmp(a, "--version"))
    {
      printf("anime-dice %s\n", VERSION);
      return 0;
    }
    if (!strcmp(a, "-n"))
    {
      if (user || i + 1 >= argc || argv[i + 1][0] == '\0' ||
          argv[i + 1][0] == '-')
      {
        fprintf(stderr, "❌ Use -n once, followed by a name.\n");
        return 1;
      }
      user = argv[++i];
    }
    else if (!choice && parse_number(a, &choice))
    {
      continue;
    }
    else
    {
      fprintf(stderr,
              "❌ Invalid argument: %s\n"
              "Run '%s --help' for usage.\n",
              a, argv[0]);
      return 1;
    }
  }

  struct timespec ts;
  timespec_get(&ts, TIME_UTC);
  srand((unsigned)ts.tv_sec ^ (unsigned)ts.tv_nsec);
  if (!choice)
    choice = rand() % TOTAL + 1;

  char body[1024];
  build_query(body, sizeof body);

  curl_global_init(CURL_GLOBAL_DEFAULT);
  char *json = fetch_json(body);
  curl_global_cleanup();
  if (!json)
    return 1;

  cJSON *root = cJSON_Parse(json);
  free(json);

  const char *titles[TOTAL];
  int count = collect_titles(root, titles);
  if (count < TOTAL)
  {
    fprintf(stderr, "❌ Expected %d anime but got %d. Try again.\n", TOTAL,
            count);
    cJSON_Delete(root);
    return 1;
  }

  /* Fisher-Yates shuffle, so a number is not tied to popularity */
  for (int i = count - 1; i > 0; i--)
  {
    int j = rand() % (i + 1);
    const char *tmp = titles[i];
    titles[i] = titles[j];
    titles[j] = tmp;
  }

  if (user)
    printf("🎉 %s, your favourite anime is %s ✨ (#%d)\n", user,
           titles[choice - 1], choice);
  else
    printf("🎉 Your favourite anime is %s ✨ (#%d)\n", titles[choice - 1],
           choice);

  cJSON_Delete(root);
  return 0;
}
