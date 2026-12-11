#include "debug.hh"
#include "socket.hh"

#include <cstdlib>
#include <iostream>
#include <span>
#include <string>

using namespace std;
const int NUM_BUFFERS = 4;
const int BUFFER_SIZE = 1024;

namespace {
void get_URL( const string& host, const string& path )
{
  debug( "Function called: get_URL( \"{}\", \"{}\" )", host, path );

  const Address url_address( host, "http" );
  debug( "Address created and URL resolved to {}", url_address.to_string() );

  TCPSocket tcp_socket;
  tcp_socket.connect( url_address );
  tcp_socket.write( "GET " + path + " HTTP/1.1\r\n" );
  tcp_socket.write( "Host: " + host + "\r\n" );
  tcp_socket.write( "Connection: close\r\n" );
  tcp_socket.write( "\r\n" );

  string buffer( BUFFER_SIZE, '\0' );
  while ( true ) {
    tcp_socket.read( buffer );
    if ( buffer == "\0\0\0\0" ) {
      break;
    }
    cout << buffer;
  }

  tcp_socket.close();
}
} // namespace

int main( int argc, char* argv[] )
{
  try {
    if ( argc <= 0 ) {
      abort(); // For sticklers: don't try to access argv[0] if argc <= 0.
    }

    auto args = span( argv, argc );

    // The program takes two command-line arguments: the hostname and "path"
    // part of the URL. Print the usage message unless there are these two
    // arguments (plus the program name itself, so arg count = 3 in total).
    if ( argc != 3 ) {
      cerr << "Usage: " << args.front() << " HOST PATH\n";
      cerr << "\tExample: " << args.front() << " stanford.edu /class/cs144\n";
      return EXIT_FAILURE;
    }

    // Get the command-line arguments.
    const string host { args[1] };
    const string path { args[2] };

    // Call the student-written function.
    get_URL( host, path );
  } catch ( const exception& e ) {
    cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
