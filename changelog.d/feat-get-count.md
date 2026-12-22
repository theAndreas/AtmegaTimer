minor

A timer in CTC tells the step its counter is at: `GetCount()`, from 0 to `GetTop()`, in the steps
`EnableCompareAt()` takes, so that an interrupt compares it with a point it set, without the
division `Read()` makes for microseconds.
