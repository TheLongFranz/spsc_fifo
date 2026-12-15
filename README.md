# spsc_fifo

This is a staging post for the Single Producer Single Consumer FIFO Message queue that is going to be used over in stompd for modifying interface parameters.

Following recommendations from several talks the test will act as the main executable which sets up a queue and waits for the producer and consumer processes to join.

```cpp
// basic usage
spsc::fifo<std::uint64_t, 2048> q;
q.try_push(42);
std::println("{}", q.try_pop());
```

## TODO

- [x] basic fifo
- []
