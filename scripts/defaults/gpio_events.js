// GPIO examples. Change 13 to the output GPIO of your board.
// The btn_c/btn_l/btn_r examples require an input port with "isButton" enabled (CHANGE interrupt).

// Click: toggle GPIO13.
on('btn_c', (gpio, value, count) => {
  $p13 = $p13 ? 0 : 255;
  log('btn_c', gpio, value, count, $p13);
});

// Long press: toggle GPIO13.
on('btn_l', (gpio, value) => {
  $p13 = $p13 ? 0 : 255;
  log('btn_l', gpio, value, $p13);
});

// Repeat while held: write the GPIO and value to the log.
on('btn_r', (gpio, value) => {
  log('btn_r', gpio, value);
});
