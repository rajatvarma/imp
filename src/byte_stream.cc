#include "byte_stream.hh"
#include "debug.hh"

using namespace std;

ByteStream::ByteStream( uint64_t capacity )
  : capacity_( capacity )
  , current_size_( 0 )
  , read_pointer_( 0 )
  , write_pointer_( 0 )
  , total_bytes_pushed_( 0 )
  , total_bytes_popped_( 0 )
  , buffer_( string( capacity, '\0' ) )
  , open_( true )
{}

bool ByteStream::ensure_consistency_() const
{
  debug( "Performing consistency check for capacity_ {} with current_size_ {} "
         "and read_pointer_ {} and write_pointer_ {}",
         capacity_,
         current_size_,
         read_pointer_,
         write_pointer_ );
  if ( write_pointer_ < read_pointer_ ) {
    return ( write_pointer_ + capacity_ - read_pointer_ ) == current_size_;
  } else if ( write_pointer_ == read_pointer_ ) {
    return current_size_ == 0 || current_size_ == capacity_;
  } else {
    return ( write_pointer_ - read_pointer_ == current_size_ );
  }
}

// Push data to stream, but only as much as available capacity allows.
void Writer::push( string data )
{
  // Early return for zero-capacity buffers;
  if ( not capacity_ ) {
    return;
  }

  if ( data.size() and not open_ ) {
    throw runtime_error( "Tried to push non-empty string to closed ByteStream." );
  }
  uint64_t bytes_to_write = min( capacity_ - current_size_, data.size() );
  if ( not ensure_consistency_() ) {
    throw runtime_error( "Indexing and size mismatch: something has gone terribly wrong." );
  }

  if ( bytes_to_write > capacity_ - write_pointer_ ) {
    uint64_t non_wraparound_bytes = min(bytes_to_write, capacity_ - write_pointer_);
    std::copy( data.begin(), data.begin() + non_wraparound_bytes, buffer_.begin() + write_pointer_ );
    uint64_t remaining_bytes = bytes_to_write - non_wraparound_bytes;
    std::copy(
      data.begin() + non_wraparound_bytes, data.begin() + non_wraparound_bytes + remaining_bytes, buffer_.begin() );
  } else {
    std::copy( data.begin(), data.begin() + bytes_to_write, buffer_.begin() + write_pointer_ );
  }

  write_pointer_ = ( write_pointer_ + bytes_to_write ) % capacity_;
  total_bytes_pushed_ += bytes_to_write;
  current_size_ += bytes_to_write;
}

// Signal that the stream has reached its ending. Nothing more will be written.
void Writer::close()
{
  open_ = false;
}

// Has the stream been closed?
bool Writer::is_closed() const
{
  return !open_;
}

// How many bytes can be pushed to the stream right now?
uint64_t Writer::available_capacity() const
{
  return capacity_ - current_size_;
}

// Total number of bytes cumulatively pushed to the stream
uint64_t Writer::bytes_pushed() const
{
  return total_bytes_pushed_;
}

// Peek at the next bytes in the buffer -- ideally as many as possible.
// It's not required to return a string_view of the *whole* buffer, but
// if the peeked string_view is only one byte at a time, it will probably force
// the caller to do a lot of extra work.
string_view Reader::peek() const
{
  if ( write_pointer_ == read_pointer_ ) {
    if ( current_size_ == 0 ) {
      return string_view( "" );
    } else {
      return string_view( buffer_.data() + read_pointer_, capacity_ - read_pointer_ );
    }
  } else if ( write_pointer_ < read_pointer_ ) {
    return string_view( buffer_.data() + read_pointer_, capacity_ - read_pointer_ );
  } else {
    return string_view( buffer_.data() + read_pointer_, write_pointer_ - read_pointer_ );
  }
}

// Remove `len` bytes from the buffer.
void Reader::pop( uint64_t len )
{
  // Early return for zero-capacity buffers;
  if ( not static_cast<bool>( capacity_ ) ) {
    return;
  }
  debug( "Reader::pop({}) starting with size {} with current read_pointer at "
         "{} and write_pointer at {}",
         len,
         current_size_,
         read_pointer_,
         write_pointer_ );
  if ( current_size_ == 0 ) {
    error_ = static_cast<bool>( len );
    return;
  }
  uint64_t num_bytes = min( len, current_size_ );
  read_pointer_ = ( read_pointer_ + num_bytes ) % capacity_;
  current_size_ -= num_bytes;
  error_ = ( error_ ) or ( num_bytes != len ) or ( not ensure_consistency_() );
  total_bytes_popped_ += num_bytes;
  debug( "Reader::pop({}) reduced buffer size to {}", len, current_size_ );
}

// Is the stream finished (closed and fully popped)?
bool Reader::is_finished() const
{
  debug( "Reader::is_finished() called with current read_pointer_ {} and "
         "write_pointer_ {} ",
         read_pointer_,
         write_pointer_ );
  return ( not open_ ) and ( current_size_ == 0 );
}

// Number of bytes currently buffered (pushed and not popped)
uint64_t Reader::bytes_buffered() const
{
  return current_size_;
}

// Total number of bytes cumulatively popped from stream
uint64_t Reader::bytes_popped() const
{
  return total_bytes_popped_;
}
