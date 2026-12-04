import pathlib,re,sys
src=pathlib.Path(sys.argv[1]); dst=pathlib.Path(sys.argv[2]); t=src.read_text(encoding='utf-8')
stub='''\n// UDRAW_EP0_DIAG_HOOK\nTU_ATTR_WEAK void tud_ep0_setup_received_cb(uint8_t rhport, tusb_control_request_t const* request) { (void)rhport; (void)request; }\n'''
pos=t.find('//--------------------------------------------------------------------+')
if pos<0: raise SystemExit('section anchor not found in usbd.c')
t=t[:pos]+stub+t[pos:]
t2,n=re.subn(r'(case\s+DCD_EVENT_SETUP_RECEIVED\s*:\s*\{?)',r'\1\n      tud_ep0_setup_received_cb(event.rhport, &event.setup_received);',t,count=1)
if n!=1: raise SystemExit('DCD_EVENT_SETUP_RECEIVED not found')
dst.parent.mkdir(parents=True,exist_ok=True);dst.write_text(t2,encoding='utf-8',newline='\n')
