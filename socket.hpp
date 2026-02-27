#ifndef socket_hpp_INCLUDED
#define socket_hpp_INCLUDED

void getline(int sock, std::string &buffer) {
  buffer.resize(256);
  int readlen = 0;
  while (true) {
    int r = read(sock, buffer.data() + readlen, buffer.size() - readlen);
    if (r < 0)
      throw std::runtime_error("Failed to read socket");
    readlen += r;
    if (r < buffer.size()) {
      break;
    }
    buffer.resize(buffer.size() * 2);
  };
  buffer.resize(readlen);
}

void post(int sock, std::string_view req) {
  int writelen = 0;
  do {
    int i = write(sock, req.data() + writelen, req.size() - writelen);
    if (i < 0)
      throw std::runtime_error("Failed to write to socket");
    writelen += i;
  } while (writelen < req.size());
}


#endif // socket_hpp_INCLUDED
