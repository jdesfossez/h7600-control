
HEADM adc 2 2 g1-out g2-out "Test Pages" "" 2 mainmenu-obj info-obj
TEXTBLOCK info 1 "Hand-written test program."
MENUPAGE mainmenu "main params" " main" 5 mix-obj trim-obj rate-obj timemenu-obj xmenu-obj
PERCENTKNOB mix "mix: %3.0f %%" "" 0 100 1 75
KNOB trim "trim: %3.0f dB" "" -20 0 1 -12
KNOB rate "rate:% 6.2f Hz" "" 0 100 0.0100 0.6600
MENUPAGE timemenu "time params" "time" 2 sync-obj time-obj
TEXTKNOB sync "t_time: %s" "" 4 2 "off" "1/4 note" "1/8 note" "1/16 note"
C_TABLE tab 4 sync-out 0 500 250 125
SKNOB3 time "time  : %4.0f ms" "" 0 1 299.9954 time-out 0.0000 2000.0000 tab-out
HMENUPAGE xmenu 1 1.0000 1.0000 "expert params" "expert" 1 fb-obj "expert"
PERCENTKNOB fb "fdbk: %3.0f %%" "" 0 100 1 20
KNOB spare "spare: %2.0f" "" 0 10 1 3
GAIN g1 adc-in1 mix-out
GAIN g2 adc-in2 mix-out
TAIL tester
