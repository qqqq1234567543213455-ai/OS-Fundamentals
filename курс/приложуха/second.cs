using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Threading;

namespace приложуха
{
    public partial class second : Form
    {
        [DllImport("C:/Users/snachi/Desktop/SPO/лабы/курс/курс/x64/Debug/clientdll.dll", CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
        public static extern bool Receiving_message(StringBuilder value);
        [DllImport("C:/Users/snachi/Desktop/SPO/лабы/курс/курс/x64/Debug/clientdll.dll", CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
        public static extern void creating_mailslot(StringBuilder message);
        [DllImport("C:/Users/snachi/Desktop/SPO/лабы/курс/курс/x64/Debug/clientdll.dll", CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
        public static extern bool sending_message(StringBuilder message, StringBuilder address);
        
        [DllImport("C:/Users/snachi/Desktop/SPO/лабы/курс/курс/x64/Debug/clientdll.dll", CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
        public static extern bool sending_message_server();
        
        [DllImport("C:/Users/snachi/Desktop/SPO/лабы/курс/курс/x64/Debug/clientdll.dll", CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
        public static extern bool Receiving_Chek();
        [DllImport("C:/Users/snachi/Desktop/SPO/лабы/курс/курс/x64/Debug/clientdll.dll", CharSet = CharSet.Unicode, CallingConvention = CallingConvention.Cdecl)]
        public static extern void close_handle();

        Thread Thread_chek_message;
        Thread Thread_check_connection;
        string recipient = "null";
        bool work = true;

        public second()
        {
            InitializeComponent();
            name.Text = $"Name: {data.Value}\n";
            creating_mailslot(data.Value);

            conclusion.SelectionAlignment = HorizontalAlignment.Center;
            conclusion.AppendText("*устройство готово к работе*\n");

            name.Text += $"PC: {data.Value.ToString()}";
            Thread_check_connection = new Thread(() => check_connection());
            Thread_check_connection.Start();

            Thread_chek_message = new Thread(() => chek_message());
            Thread_chek_message.Start();
        }
        public void chek_message()
        {
            StringBuilder r_message = new StringBuilder("", 190);
            while (work) {
                if (state.Text == "Состояние: в сети") { 
                    if (Receiving_message(r_message)){
                        if (r_message.ToString().Substring(0, Math.Min(r_message.Length, 10)) == "/new user "){
                            Invoke(new Action(() => conclusion.SelectionAlignment = HorizontalAlignment.Center));
                            Invoke(new Action(() => conclusion.AppendText("*" + r_message.ToString().Substring(1) + "*\n")));
                            if (listBox1.Items.Count == 0)
                                Invoke(new Action(() => listBox1.Items.Insert(0, "ALL")));
                            Invoke(new Action(() => listBox1.Items.Insert(listBox1.Items.Count, r_message.ToString().Substring(10))));
                        }
                        else {
                            if (r_message.ToString().Substring(0, Math.Min(r_message.Length, 7)) == "/close "){
                                
                                if (listBox1.Items.Count == 2){
                                    Invoke(new Action(() => listBox1.Items.Clear()));
                                    recipient = "null";
                                }
                                else { 
                                    if(recipient == r_message.ToString().Substring(7))
                                        recipient = "null";
                                    Invoke(new Action(() => listBox1.Items.Remove(r_message.ToString().Substring(7))));
                                }   
                                Invoke(new Action(() => conclusion.SelectionAlignment = HorizontalAlignment.Center));
                                Invoke(new Action(() => conclusion.AppendText("*" + r_message.ToString().Substring(1) + "*\n")));
                            }else{
                                Invoke(new Action(() => conclusion.SelectionAlignment = HorizontalAlignment.Left));
                                Invoke(new Action(() => conclusion.AppendText(r_message + "\n")));
                            }
                        }
                    }
                }
                Thread.Sleep(20);
            }
        }

        public void check_connection()
        {
            StringBuilder r_message = new StringBuilder("", 190);
            int lose = 0;
            while (work)
            {
                if (state.Text == "Состояние: не в сети")
                {
                    if (sending_message_server()){    
                        Thread.Sleep(100);
                        if (Receiving_message(r_message))
                            if (r_message.ToString() == "Подключено") { 
                                Invoke(new Action(() => state.Text = "Состояние: в сети"));
                                Invoke(new Action(() => conclusion.SelectionAlignment = HorizontalAlignment.Center));
                                Invoke(new Action(() => conclusion.AppendText("*связь с сервером установлена*\n")));
                                Invoke(new Action(() => listBox1.Items.Clear()));
                            }
                    }
                    Thread.Sleep(20);
                }
                else{
                    lose ++;
                    if (Receiving_Chek()) lose = 0;
                    Thread.Sleep(50);
                    if (lose == 2){
                        lose = 0;
                        recipient = "null";
                        Invoke(new Action(() => state.Text = "Состояние: не в сети"));
                        Invoke(new Action(() => listBox1.Items.Clear()));
                        Invoke(new Action(() => conclusion.SelectionAlignment = HorizontalAlignment.Center));
                        Invoke(new Action(() => conclusion.AppendText ("*сервак упал*\n")));
                    }
                }
            }
        }

        private void button1_Click(object sender, EventArgs e)
        {
            if(richTextBox1.Text != "")
                if (recipient != "null"){
                    if (sending_message(new StringBuilder(richTextBox1.Text), new StringBuilder(recipient)))
                    {
                        conclusion.SelectionAlignment = HorizontalAlignment.Right;
                        conclusion.AppendText(richTextBox1.Text + " <(" + recipient + ")\n");
                        richTextBox1.Text = "";
                    }
                }else{
                    if(state.Text == "Состояние: не в сети"){
                        conclusion.SelectionAlignment = HorizontalAlignment.Center;
                        conclusion.AppendText("*связь с сервером отсутсвует*\n");
                    }else{
                        conclusion.SelectionAlignment = HorizontalAlignment.Center;
                        conclusion.AppendText("*Выберите адресата*\n");
                    }
                }
        }


        private void listBox1_SelectedIndexChanged(object sender, EventArgs e)
        {
            if(listBox1.SelectedItem != null)
                recipient = listBox1.SelectedItem.ToString();
        }
        private void Form1_FormClosing(object sender, FormClosingEventArgs e)
        {
            work = false;
            close_handle();
            Thread_check_connection.Abort();
            Thread_chek_message.Abort();
        }
    }
}
