# spsc_fifo

This is a staging post for the Single Producer Single Consumer FIFO Message queue that is going to be used over in stompd for modifying interface parameters.

Following recommendations from several talks the test will act as the main executable which sets up a queue and waits for the producer and consumer processes to join.

## Examples

### basic single-threaded usage

```cpp
  spsc::fifo<std::string_view, 2048> q{};
  const auto                         messages = {"I'm", "afraid", "I", "can't", "do", "that"};
  
  for (const auto& msg: messages) {
    q.try_push(msg) ? std::println("success") : std::println("failure");
  }

  auto result = q.try_pop();
  while (result.has_value()) {
    std::println("{}", result.value());
    result = q.try_pop();
  }
  CHECK_FALSE(result.has_value());
```

## TODO

- [x] basic fifo
- []
