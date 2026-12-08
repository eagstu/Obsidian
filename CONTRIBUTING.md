# Contribuir

1. Faca um fork e crie uma branch: `git checkout -b minha-feature`
2. Commits pequenos e descritivos
3. Rode local: `make test` e `cargo build`
4. Abra um Pull Request descrevendo o que mudou e por que

Regras da beta:

- codigo C sem comentarios, nomes claros
- toda funcao nativa nova entra com exemplo em `examples/`
- CI verde obrigatorio antes do merge

Ideias bem-vindas: compilar para bytecode, strings interpoladas, import de arquivos, mais tipos numericos.
